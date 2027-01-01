# ビルド / Build

## 日本語

対象は Windows x86_64 だけです。画面を Win32 で描いているため、macOS では作れません。

VST3 SDK はリポジトリに含めず、ビルド時に取得します。固定対象は VST3 SDK 3.8.1、コミット `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96` です。VSTGUI は使いません。

必要なもの:

- Visual Studio 2022 または Build Tools の「Desktop development with C++」
- CMake 3.25 以上
- Git（`-BootstrapSdk` を使う場合）

**Developer PowerShell for VS 2022** から、SDK の取得・CMake 構成・Release ビルドを一度に行えます。

```powershell
.\scripts\build-windows.ps1 -BootstrapSdk
```

SDK を別の場所へ置く場合:

```powershell
.\scripts\build-windows.ps1 -SdkRoot D:\SDK\vst3sdk
```

生成物は `build\VST3\Release\vst2413.vst3` です。フォルダー単位で扱ってください。配布用の ZIP を作るには:

```powershell
.\scripts\package-release.ps1 -Version 2.0.0
```

`source/FontData.cpp` は RetroDotGothicN98 から作った生成物です。作り直す時だけ、Pillow を入れた Python で `tools/make_font.py` を使います。

## English

Only Windows x86_64 is supported. The editor is drawn with Win32, so it cannot be built on macOS.

The VST3 SDK is not committed to this repository; it is fetched at build time. The pinned target is VST3 SDK 3.8.1, commit `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96`. VSTGUI is not used.

Requirements:

- Visual Studio 2022 or Build Tools with “Desktop development with C++”
- CMake 3.25 or newer
- Git (when using `-BootstrapSdk`)

From **Developer PowerShell for VS 2022**, fetch the SDK, configure CMake, and build Release in one step:

```powershell
.\scripts\build-windows.ps1 -BootstrapSdk
```

To use an SDK in another location:

```powershell
.\scripts\build-windows.ps1 -SdkRoot D:\SDK\vst3sdk
```

The result is `build\VST3\Release\vst2413.vst3`. Treat it as a complete folder. To create a release ZIP:

```powershell
.\scripts\package-release.ps1 -Version 2.0.0
```

`source/FontData.cpp` is generated from RetroDotGothicN98. To regenerate it, use `tools/make_font.py` with Python and Pillow.
