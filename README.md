# VST2413 FM シンセサイザー / リズム音源

![VST Compatible](docs/assets/VST_Compatible_Logo_Steinberg_with_TM.png)

YM2413 (OPLL) をエミュレートする、Windows 用の 64-bit VST3 インストゥルメントのセットです。MSX の FM-PAC と Sega Master System で親しまれた音色を、現代の DAW で演奏・オートメーションできます。

| プラグイン | 内容 |
| --- | --- |
| VST2413 | メロディ音源。内蔵音色とユーザー音色 |
| VST2413R | リズム音源。バスドラム、スネア、ハイハット、タム、シンバル |

### VST2413

![VST2413 の画面](docs/assets/screen.png)

- 内蔵音色（@0 ～ @48 のうち15音色）とユーザー音色（@63 ～ @127）を、1つの画面と音色番号で扱います。
- MIDI のプログラムチェンジの番号が、そのまま音色番号になります。
- 最大 9 音。1音だけ鳴らす MONO にも切り替えられます。ピッチベンドに対応し、基準音（A4 = 410 ～ 459 Hz）と移調を設定できます。
- 画面の表示は、日本語と英語を切り替えられます。

### VST2413R

![VST2413R の画面](docs/assets/screen-r.png)

- GM の配置に合わせた MIDI ノートで鳴らします。画面のパッドをクリックしても鳴ります。
- タムは、5つの高さ（5 TOMS）と3つの高さ（3 TOMS）から選べます。
- VST2413 と同じく、音を重ねる POLY と、1音だけ鳴らす MONO を切り替えられます。

これは [keijiro/vst2413](https://github.com/keijiro/vst2413) を基にした派生 VST3 ポートです。原版と同一であるとは主張しません。旧版の VST2413P / R / S は [ym2413_vst3-public](https://github.com/ruliciamisaki/ym2413_vst3-public) にあります。VST2413 は旧版の P / S とは別のプラグインなので並べて使えますが、P / S を使った曲は自動では切り替わりません。VST2413R は旧版の R を置き換える新しい版です。

## 導入

ZIP には両方のプラグインが入っています。`vst2413.vst3` と `vst2413r.vst3` を、それぞれ**フォルダーごと** `C:\Program Files\Common Files\VST3\` へコピーし、DAW で再スキャンします。詳しくは [docs/INSTALL.md](docs/INSTALL.md)、使い方は [docs/USAGE.md](docs/USAGE.md)、ビルドは [docs/BUILD.md](docs/BUILD.md) を見てください。

## ライセンスと謝辞

配布・改変・商用利用は、同梱する第三者通知を守る限り可能です。emu2413 の原文通知を削除・改変せず、改変版であることを明示してください。条件は [LICENSE](LICENSE) と [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)、由来と変更は [NOTICE.md](NOTICE.md)、謝辞は [ACKNOWLEDGMENTS.md](ACKNOWLEDGMENTS.md) にあります。

VST および VST Compatible ロゴは Steinberg Media Technologies GmbH の商標です。このプロジェクトは Steinberg または原版作者による承認・支援・提携を意味しません。

---

# VST2413 FM Synthesizer / Rhythm Instrument

A set of two 64-bit VST3 instruments for Windows that emulate the YM2413 (OPLL), the FM chip of the MSX FM-PAC and the Sega Master System.

**VST2413** — melody

- Built-in presets (15 tones within @0–@48) and user patches (@63–@127) share one editor and one set of program numbers.
- MIDI program change numbers are the program numbers themselves.
- Nine voices, switchable to mono, pitch bend, A4 tuning (410–459 Hz), and transposition.
- The editor can be shown in English or Japanese.

**VST2413R** — rhythm

- Bass drum, snare, hi-hat, toms, and cymbal on GM drum notes, or by clicking the pads.
- Toms at five or three pitches, and the same POLY / MONO switch as VST2413.

This is a derived VST3 port of [keijiro/vst2413](https://github.com/keijiro/vst2413). It is not represented as the original work. The older VST2413P / R / S are in [ym2413_vst3-public](https://github.com/ruliciamisaki/ym2413_vst3-public). VST2413 is a separate plug-in and can be installed beside the older P / S, but projects using those are not migrated. VST2413R is a newer version that replaces the older R.

## Installation

The ZIP contains both plug-ins. Copy the complete `vst2413.vst3` and `vst2413r.vst3` **folders** to `C:\Program Files\Common Files\VST3\`, then rescan in your DAW. See [docs/INSTALL.md](docs/INSTALL.md), [docs/USAGE.md](docs/USAGE.md), and [docs/BUILD.md](docs/BUILD.md).

## License and acknowledgements

Distribution, modification, and commercial use are permitted when the bundled third-party notices are observed. Retain the emu2413 notice without alteration and plainly mark altered source versions. Terms are in [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), provenance in [NOTICE.md](NOTICE.md), and acknowledgements in [ACKNOWLEDGMENTS.md](ACKNOWLEDGMENTS.md).

VST and the VST Compatible logo are trademarks of Steinberg Media Technologies GmbH. This project is not endorsed by, sponsored by, or affiliated with Steinberg or the original author.
