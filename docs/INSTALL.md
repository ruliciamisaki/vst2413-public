# インストール / Installation

![VST Compatible](assets/VST_Compatible_Logo_Steinberg_with_TM.png)

## 日本語

1. `VST2413-*-windows-x86_64.zip` を展開します。
2. `vst2413.vst3`（メロディ）と `vst2413r.vst3`（リズム）を、**フォルダーのまま**次のいずれかへコピーします。フォルダーの中にある同じ名前のファイルだけをコピーしないでください。音は出ても画面が出ないなど、正しく動きません。片方だけ使う場合は、そのフォルダーだけで構いません。
   - 全ユーザー: `C:\Program Files\Common Files\VST3\`
   - 現在のユーザーのみ: `%LOCALAPPDATA%\Programs\Common\VST3\`
3. DAW でプラグインを再スキャンします。Cubase では **Studio > VST Plug-in Manager** から行います。
4. インストゥルメントトラックへ VST2413 または VST2413R を追加します。

旧版（1.0.0）の `vst2413r.vst3` が入っている場合は、DAW を閉じ、古いフォルダーを VST3 フォルダーの外へ移してから入れてください。同じプラグインの新しい版として扱われます。旧版の `vst2413p.vst3` と `vst2413s.vst3` は、残しておいても構いません。

自分でビルドした場合は、管理者権限の PowerShell から次のコマンドでも入れられます。

```powershell
.\scripts\install-windows.ps1
```

ユーザー専用ディレクトリへ入れる例です。

```powershell
.\scripts\install-windows.ps1 -Destination "$env:LOCALAPPDATA\Programs\Common\VST3"
```

削除する場合は、DAW を閉じてから、インストール先の `vst2413.vst3` と `vst2413r.vst3` のフォルダーを削除します。

## English

1. Extract `VST2413-*-windows-x86_64.zip`.
2. Copy `vst2413.vst3` (melody) and `vst2413r.vst3` (rhythm) as complete **folders** to one of these locations. Do not copy only the file of the same name inside a folder: the plug-in may make sound but show no editor. If you need only one of the two, copy only that folder.
   - All users: `C:\Program Files\Common Files\VST3\`
   - Current user: `%LOCALAPPDATA%\Programs\Common\VST3\`
3. Rescan plug-ins in your DAW. In Cubase, use **Studio > VST Plug-in Manager**.
4. Add VST2413 or VST2413R to an instrument track.

If the older `vst2413r.vst3` (1.0.0) is installed, close the DAW and move the old folder out of the VST3 folder first. The new one is a newer version of the same plug-in. The older `vst2413p.vst3` and `vst2413s.vst3` can stay.

If you built it yourself, you can also install it from an elevated PowerShell:

```powershell
.\scripts\install-windows.ps1
```

For a per-user installation:

```powershell
.\scripts\install-windows.ps1 -Destination "$env:LOCALAPPDATA\Programs\Common\VST3"
```

To uninstall, close the DAW and remove the `vst2413.vst3` and `vst2413r.vst3` folders from the chosen location.
