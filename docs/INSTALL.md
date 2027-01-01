# インストール / Installation

![VST Compatible](assets/VST_Compatible_Logo_Steinberg_with_TM.png)

## 日本語

1. `VST2413-*-windows-x86_64.zip` を展開します。
2. `vst2413.vst3` を、**フォルダーのまま**次のいずれかへコピーします。中の DLL だけをコピーしても認識されません。
   - 全ユーザー: `C:\Program Files\Common Files\VST3\`
   - 現在のユーザーのみ: `%LOCALAPPDATA%\Programs\Common\VST3\`
3. DAW でプラグインを再スキャンします。Cubase では **Studio > VST Plug-in Manager** から行います。
4. インストゥルメントトラックへ VST2413 を追加します。

自分でビルドした場合は、管理者権限の PowerShell から次のコマンドでも入れられます。

```powershell
.\scripts\install-windows.ps1
```

ユーザー専用ディレクトリへ入れる例です。

```powershell
.\scripts\install-windows.ps1 -Destination "$env:LOCALAPPDATA\Programs\Common\VST3"
```

削除する場合は、DAW を閉じてから、インストール先の `vst2413.vst3` フォルダーを削除します。

## English

1. Extract `VST2413-*-windows-x86_64.zip`.
2. Copy `vst2413.vst3` as a complete **folder** to one of these locations. The DLL inside it is not recognised on its own.
   - All users: `C:\Program Files\Common Files\VST3\`
   - Current user: `%LOCALAPPDATA%\Programs\Common\VST3\`
3. Rescan plug-ins in your DAW. In Cubase, use **Studio > VST Plug-in Manager**.
4. Add VST2413 to an instrument track.

If you built it yourself, you can also install it from an elevated PowerShell:

```powershell
.\scripts\install-windows.ps1
```

For a per-user installation:

```powershell
.\scripts\install-windows.ps1 -Destination "$env:LOCALAPPDATA\Programs\Common\VST3"
```

To uninstall, close the DAW and remove the `vst2413.vst3` folder from the chosen location.
