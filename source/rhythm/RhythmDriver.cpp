#include "RhythmDriver.h"
#include "emu2413/emu2413.h"
#include <cmath>

#ifdef _WIN32
#define snprintf _snprintf
#endif

namespace {
    // OPLL master clock = 3.579545 MHz
    const unsigned int kMasterClock = 3579545;
    
#pragma mark
#pragma mark OPLL controller functions

    namespace OPLLC {
        // Channel 9 F-Number and block, which set the pitch of the tom (ML = 5).
        struct TomPitch {
            int fnum;
            int block;
        };

        const TomPitch kTomPitches[] = {
            { 448, 0 }, // 47: 212 Hz, the setting advised by Yamaha
            { 336, 0 }, // 43: 159 Hz, a perfect fourth below 47
            { 394, 0 }, // 45: 187 Hz
            { 507, 0 }, // 48: 240 Hz
            { 299, 1 }, // 50: 283 Hz, a perfect fourth above 47
            // 45 and 48 divide the steps 43-47 and 47-50 in the ratios measured from the toms of
            // a GM sound module (akiyoshiogata.com/midi/gm/1703.html): 45 lies at 55 % and 48 at
            // 43 % of their steps, in semitones.
        };

        void ResetRhythmMode(OPLL* opll, const TomPitch& tom) {
            OPLL_writeReg(opll, 0x0e, 0x20);
            OPLL_writeReg(opll, 0x16, 0x20);
            OPLL_writeReg(opll, 0x17, 0x50);
            OPLL_writeReg(opll, 0x18, tom.fnum & 0xff);
            OPLL_writeReg(opll, 0x26, 0x05);
            OPLL_writeReg(opll, 0x27, 0x05);
            OPLL_writeReg(opll, 0x28, (tom.block << 1) | (tom.fnum >> 8));
        }
        
        void SendKeyState(OPLL* opll, int state) {
            OPLL_writeReg(opll, 0xe, 0x20 + (state & 0x1f));
        }
        
        void SetVolumeRegisters(OPLL* opll, const float* volumes, int position) {
            int data1 = (1.0f - volumes[position & 6]) * 15;
            int data2 = (1.0f - volumes[position | 1]) * 15;
            OPLL_writeReg(opll, 0x36 + position / 2, data1 + (data2 << 4));
        }
    }

#pragma mark
#pragma mark Utility functions
    
    int NoteToKeyBit(int note) {
        switch (note) {
            case 36:
                return 16; // kick
            case 38:
                return 8; // snare
            case 43:
            case 45:
            case 47:
            case 48:
            case 50:
                return 4; // tom
            case 49:
            case 51:
                return 2; // cymbal
            case 42:
            case 44:
                return 1; // hat
        }
        return 0;
    }
    
    // Maps a key bit (1 << index) to the emulator's mute mask for that drum.
    const unsigned int kDrumMasks[] = {
        OPLL_MASK_HH, OPLL_MASK_CYM, OPLL_MASK_TOM, OPLL_MASK_SD, OPLL_MASK_BD
    };

    int KeyBitToIndex(int bit) {
        int index = 0;
        while (bit >>= 1) index++;
        return index;
    }

    int NoteToVolumeRegisterPosition(int note) {
        switch (note) {
            case 36:
                return 0; // kick
            case 38:
                return 2; // snare
            case 43:
            case 45:
            case 47:
            case 48:
            case 50:
                return 5; // tom
            case 49:
            case 51:
                return 4; // cymbal
            case 42:
            case 44:
                return 3; // hat
        }
        return 1; // null
    }
}

int RhythmDriver::NoteToChip(int note) const {
    switch (note) {
        case 43: // High Floor Tom
            return kChipTom43;
        case 45: // Low Tom
            return threeToms_ ? kChipTom43 : kChipTom45;
        case 48: // High Mid Tom
            return threeToms_ ? kChipMain : kChipTom48;
        case 50: // High Tom
            return kChipTom50;
    }
    return kChipMain; // includes 47, Low-Mid Tom
}

#pragma mark
#pragma mark Creation and destruction

RhythmDriver::RhythmDriver(unsigned int sampleRate)
:   mono_(false),
    threeToms_(false),
    lastHit_(-1),
    lastOutput_(0),
    tail_(0),
    tailDecay_(0)
{
    for (int c = 0; c < kChips; c++) {
        Chip& chip = chips_[c];
        chip.state = 0;
        for (int i = 0; i < 6; i++) chip.volumes[i] = 0;
        for (int i = 0; i < 5; i++) chip.heldNotes[i] = -1;
        chip.opll = OPLL_new(kMasterClock, sampleRate);
        OPLLC::ResetRhythmMode(chip.opll, OPLLC::kTomPitches[c]);
    }
    SetSampleRate(sampleRate);
}

RhythmDriver::~RhythmDriver() {
    for (int c = 0; c < kChips; c++) OPLL_delete(chips_[c].opll);
}

#pragma mark
#pragma mark Output setting

void RhythmDriver::SetSampleRate(unsigned int sampleRate) {
    for (int c = 0; c < kChips; c++) OPLL_set_rate(chips_[c].opll, sampleRate);
    tailDecay_ = std::exp(-1.0f / (0.001f * sampleRate));
}

void RhythmDriver::SetThreeToms(bool threeToms) {
    if (threeToms == threeToms_) return;
    // A held note may belong to another chip after the switch, so release the toms now.
    const int tomBit = NoteToKeyBit(47);
    for (int c = 0; c < kChips; c++) {
        chips_[c].state &= ~tomBit;
        OPLLC::SendKeyState(chips_[c].opll, chips_[c].state);
    }
    threeToms_ = threeToms;
}

#pragma mark
#pragma mark Key on and off

void RhythmDriver::KeyOn(int note, float velocity) {
    const int bit = NoteToKeyBit(note);
    if (bit == 0) return;
    const int drum = KeyBitToIndex(bit);
    const int target = NoteToChip(note);
    const int hit = target * 8 + drum;

    if (mono_) {
        if (lastHit_ != hit) tail_ = lastOutput_;
        for (int c = 0; c < kChips; c++) OPLL_setMask(chips_[c].opll, OPLL_MASK_RHYTHM);
    }
    lastHit_ = hit;

    Chip& chip = chips_[target];
    OPLL_setMask(chip.opll, OPLL_setMask(chip.opll, 0) & ~kDrumMasks[drum]);
    // The chip starts a drum only when its key bit rises, so release a held one first.
    if (chip.state & bit) OPLLC::SendKeyState(chip.opll, chip.state & ~bit);
    chip.state |= bit;
    chip.heldNotes[drum] = note;
    int vrp = NoteToVolumeRegisterPosition(note);
    chip.volumes[vrp] = velocity;
    OPLLC::SetVolumeRegisters(chip.opll, chip.volumes, vrp);
    OPLLC::SendKeyState(chip.opll, chip.state);
}

void RhythmDriver::KeyOff(int note) {
    const int bit = NoteToKeyBit(note);
    if (bit == 0) return;
    Chip& chip = chips_[NoteToChip(note)];
    // Ignore the release of a note that another note on the same drum has replaced.
    if (chip.heldNotes[KeyBitToIndex(bit)] != note) return;
    chip.state &= ~bit;
    OPLLC::SendKeyState(chip.opll, chip.state);
}

void RhythmDriver::KeyOffAll() {
    for (int c = 0; c < kChips; c++) {
        chips_[c].state = 0;
        OPLLC::SendKeyState(chips_[c].opll, 0);
    }
}

#pragma mark
#pragma mark Output processing

float RhythmDriver::Step() {
    int sum = 0;
    for (int c = 0; c < kChips; c++) sum += OPLL_calc(chips_[c].opll);
    lastOutput_ = (4.0f / 32767) * sum + tail_;
    tail_ *= tailDecay_;
    if (std::fabs(tail_) < 1e-6f) tail_ = 0;
    return lastOutput_;
}
