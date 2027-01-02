#ifndef __RhythmDriver__
#define __RhythmDriver__

#include <string>

extern "C" {
    struct __OPLL;
}

class RhythmDriver {
public:
    typedef std::string String;
    
    RhythmDriver(unsigned int sampleRate);
    ~RhythmDriver();
    
    void SetSampleRate(unsigned int sampleRate);
    
    // Mono: a new hit silences whatever is still ringing. Poly: hits ring together.
    void SetMono(bool mono) { mono_ = mono; }

    // Five toms: notes 43, 45, 47, 48 and 50 each have their own pitch.
    // Three toms: 43 and 45 share the lowest pitch, 47 and 48 the middle one.
    void SetThreeToms(bool threeToms);

    void KeyOn(int note, float velocity);
    void KeyOff(int note);
    void KeyOffAll();
    
    float Step();
    
private:
    // The chip plays its tom at the pitch of channel 9, whose phase also shapes the cymbal and
    // the hi-hat. The other toms get a chip each so that nothing else is detuned.
    enum { kChipMain, kChipTom43, kChipTom45, kChipTom48, kChipTom50, kChips };

    struct Chip {
        struct __OPLL* opll;
        int state;
        float volumes[6];
        int heldNotes[5]; // last note that hit each key bit
    };

    int NoteToChip(int note) const;

    RhythmDriver(const RhythmDriver&);
    RhythmDriver& operator=(const RhythmDriver&);

    Chip chips_[kChips];
    bool mono_;
    bool threeToms_;
    int lastHit_;
    float lastOutput_;
    float tail_; // fades out the level a choked drum stopped at, to avoid a click
    float tailDecay_;
};

#endif
