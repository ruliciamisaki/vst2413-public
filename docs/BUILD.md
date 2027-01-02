# ビルド / Build

## 日本語

対象は Windows x86_64 だけです。画面を Win32 で描いているため、macOS では作れません。

VST3 SDK はリポジトリに含めず、ビルド時に取得します。固定対象は VST3 SDK 3.8.1、コミット `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96` です。VSTGUI は使いません。

必要なもの:

- Visual Studio 2022 以降、または Build Tools の「Desktop development with C++」
- CMake 3.25 以上（Visual Studio 2026 では 4.2 以上）
- Git（`-BootstrapSdk` を使う場合）

Visual Studio の **Developer PowerShell** から、SDK の取得・CMake 構成・Release ビルドを一度に行えます。

```powershell
.\scripts\build-windows.ps1 -BootstrapSdk
```

SDK を別の場所へ置く場合:

```powershell
.\scripts\build-windows.ps1 -SdkRoot D:\SDK\vst3sdk
```

生成物は `build\VST3\Release\` の `vst2413.vst3` と `vst2413r.vst3` です。フォルダー単位で扱ってください。両方入りの配布用 ZIP は、次で `dist\` に作れます。版の番号は `CMakeLists.txt` から取ります。

```powershell
.\scripts\package-release.ps1
```

`source/FontData.cpp` は RetroDotGothicN98 から作った生成物です。作り直す時だけ、Pillow を入れた Python で `tools/make_font.py` を使います。`source/rhythm/RhythmFont.h` も同じフォントの ASCII の字形です。

## English

Only Windows x86_64 is supported. The editor is drawn with Win32, so it cannot be built on macOS.

The VST3 SDK is not committed to this repository; it is fetched at build time. The pinned target is VST3 SDK 3.8.1, commit `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96`. VSTGUI is not used.

Requirements:

- Visual Studio 2022 or newer, or Build Tools, with “Desktop development with C++”
- CMake 3.25 or newer (4.2 or newer for Visual Studio 2026)
- Git (when using `-BootstrapSdk`)

From the **Developer PowerShell** of Visual Studio, fetch the SDK, configure CMake, and build Release in one step:

```powershell
.\scripts\build-windows.ps1 -BootstrapSdk
```

To use an SDK in another location:

```powershell
.\scripts\build-windows.ps1 -SdkRoot D:\SDK\vst3sdk
```

The results are `vst2413.vst3` and `vst2413r.vst3` in `build\VST3\Release\`. Treat each as a complete folder. To create a release ZIP with both in `dist\`, named after the version in `CMakeLists.txt`:

```powershell
.\scripts\package-release.ps1
```

`source/FontData.cpp` is generated from RetroDotGothicN98. To regenerate it, use `tools/make_font.py` with Python and Pillow.
