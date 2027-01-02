# 由来と変更の通知 / Provenance and modification notice

## 日本語

このリポジトリは [keijiro/vst2413](https://github.com/keijiro/vst2413) を出発点に、64-bit VST3 としてビルドできるよう整備した派生版です。原版を作者自身が変更・公開したものではありません。

`source/emu2413/emu2413.c` は Mitsutaka Okazaki 氏の emu2413 を含みます。Windows ヘッダーと列挙子が衝突しないよう、エンベロープ状態の列挙子へ `EG_` 接頭辞を付けるだけの変更を加えました。音源アルゴリズムや音色テーブルは変更していません。この変更済みソースには、ファイル先頭にも改変版である旨を明記しています。

`source/` にある VST2413 の本体は、この派生版の VST2413P と VST2413S（[ym2413_vst3-public](https://github.com/ruliciamisaki/ym2413_vst3-public)）を1つにまとめ、新しく書き直したものです。画面の作りは VOPMex 2.0（VST3 版）の画面に倣っています。`source/FontData.cpp` は、RetroDotGothicN98（DotGothic16 の改変版、SIL OFL 1.1）から16ドットの字形を抜き出したものです。

`source/rhythm/` は、同じ派生版の VST2413R を移し、タムの高さの切り替え、POLY / MONO、新しい画面を加えたものです。`source/rhythm/RhythmFont.h` も、RetroDotGothicN98 から抜き出した字形です。

VST3 SDK 3.8.1（コミット `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96`）はビルド時の依存関係です。SDK 本体は本リポジトリに含めず、MIT ライセンスに従って取得します。

## English

This repository is a derived buildable 64-bit VST3 port of [keijiro/vst2413](https://github.com/keijiro/vst2413). It is not presented as an author-maintained release of the original project.

`source/emu2413/emu2413.c` includes Mitsutaka Okazaki's emu2413. Its envelope-state enumerators have been prefixed with `EG_` solely to avoid collisions with Windows headers. The sound algorithm and tone tables were not changed. The file itself is plainly marked as an altered source version.

VST2413, in `source/`, is a rewrite that combines VST2413P and VST2413S of the earlier port ([ym2413_vst3-public](https://github.com/ruliciamisaki/ym2413_vst3-public)). Its editor is modelled on that of VOPMex 2.0 (VST3). `source/FontData.cpp` contains 16-pixel glyphs extracted from RetroDotGothicN98, a modified version of DotGothic16 under the SIL OFL 1.1.

`source/rhythm/` is VST2413R moved from the same port, with switchable tom pitches, POLY / MONO, and a new editor added. `source/rhythm/RhythmFont.h` also contains glyphs extracted from RetroDotGothicN98.

VST3 SDK 3.8.1 (commit `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96`) is a build-time dependency. The SDK is not bundled in this repository and is obtained under its MIT license.
