# VST2413 FM シンセサイザー

![VST Compatible](docs/assets/VST_Compatible_Logo_Steinberg_with_TM.png)

YM2413 (OPLL) をエミュレートする、Windows 用の 64-bit VST3 インストゥルメントです。MSX の FM-PAC と Sega Master System で親しまれた音色を、現代の DAW で演奏・オートメーションできます。

![VST2413 の画面](docs/assets/screen.png)

- 内蔵音色（@0 ～ @48 のうち15音色）とユーザー音色（@63 ～ @127）を、1つの画面と音色番号で扱います。
- MIDI のプログラムチェンジの番号が、そのまま音色番号になります。
- 最大 9 音。1音だけ鳴らす MONO にも切り替えられます。ピッチベンドに対応し、基準音（A4 = 410 ～ 459 Hz）と移調を設定できます。

これは [keijiro/vst2413](https://github.com/keijiro/vst2413) を基にした派生 VST3 ポートです。原版と同一であるとは主張しません。リズム音源や、旧版の VST2413P / R / S は [ym2413_vst3-public](https://github.com/ruliciamisaki/ym2413_vst3-public) にあります。旧版とは別のプラグインなので並べて使えますが、旧版を使った曲は自動では切り替わりません。

## 導入

`vst2413.vst3` **フォルダー全体**を `C:\Program Files\Common Files\VST3\` へコピーし、DAW で再スキャンします。詳しくは [docs/INSTALL.md](docs/INSTALL.md)、使い方は [docs/USAGE.md](docs/USAGE.md)、ビルドは [docs/BUILD.md](docs/BUILD.md) を見てください。

## ライセンスと謝辞

配布・改変・商用利用は、同梱する第三者通知を守る限り可能です。emu2413 の原文通知を削除・改変せず、改変版であることを明示してください。条件は [LICENSE](LICENSE) と [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)、由来と変更は [NOTICE.md](NOTICE.md)、謝辞は [ACKNOWLEDGMENTS.md](ACKNOWLEDGMENTS.md) にあります。

VST および VST Compatible ロゴは Steinberg Media Technologies GmbH の商標です。このプロジェクトは Steinberg または原版作者による承認・支援・提携を意味しません。

---

# VST2413 FM Synthesizer

A 64-bit VST3 instrument for Windows that emulates the YM2413 (OPLL), the FM chip of the MSX FM-PAC and the Sega Master System.

- Built-in presets (15 tones within @0–@48) and user patches (@63–@127) share one editor and one set of program numbers.
- MIDI program change numbers are the program numbers themselves.
- Nine voices, switchable to mono, pitch bend, A4 tuning (410–459 Hz), and transposition.

This is a derived VST3 port of [keijiro/vst2413](https://github.com/keijiro/vst2413). It is not represented as the original work. The rhythm instrument and the older VST2413P / R / S are in [ym2413_vst3-public](https://github.com/ruliciamisaki/ym2413_vst3-public). VST2413 is a separate plug-in and can be installed beside them, but projects using them are not migrated.

## Installation

Copy the complete `vst2413.vst3` **folder** to `C:\Program Files\Common Files\VST3\`, then rescan in your DAW. See [docs/INSTALL.md](docs/INSTALL.md), [docs/USAGE.md](docs/USAGE.md), and [docs/BUILD.md](docs/BUILD.md).

## License and acknowledgements

Distribution, modification, and commercial use are permitted when the bundled third-party notices are observed. Retain the emu2413 notice without alteration and plainly mark altered source versions. Terms are in [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), provenance in [NOTICE.md](NOTICE.md), and acknowledgements in [ACKNOWLEDGMENTS.md](ACKNOWLEDGMENTS.md).

VST and the VST Compatible logo are trademarks of Steinberg Media Technologies GmbH. This project is not endorsed by, sponsored by, or affiliated with Steinberg or the original author.
