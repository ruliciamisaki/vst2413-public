# VST2413 ユーザーガイド / User guide

## 日本語

### 1. 最初に

YM2413（OPLL）を再現する、モノラル出力の VST3 インストゥルメントが2つ入っています。

| プラグイン | 使いどころ |
| --- | --- |
| VST2413 | メロディやベースを、内蔵音色とユーザー音色で鳴らしたいとき（2 ～ 6 章） |
| VST2413R | YM2413 のドラム音を鳴らしたいとき（7 章） |

Cubase ではインストゥルメントトラックを追加し、どちらかを選びます。両方を使う曲では、トラックを2つ作ってください。鍵盤、MIDI キーボード、または MIDI パートからノートを送れば発音します。

VST2413 で同時に鳴るのは最大 9 音です（VOICE MODE が POLY のとき）。10 音目からは、先に鳴っている音を止めて鳴らします。出力はモノラルなので、ステレオ上の位置や空間処理は Cubase 側のパン、コーラス、ディレイ、リバーブなどで行います。

### 2. YM2413 を理解するための最小知識

YM2413 は、1つの音を2つのオペレータで作る FM 音源です。

- **MODULATOR（M）**は、主に倍音の量や音の硬さを作ります。
- **CARRIER（C）**は、最終的に聞こえる音量と音量変化の骨格を作ります。

基本的には、CARRIER で音の立ち上がりと長さを作り、MODULATOR の LEVEL、MUL、エンベロープ、FEEDBACK で音色を変えます。VST2413 では、チップ内蔵の15音色と、8バイト相当のユーザー音色を使えます。

YM2413 のユーザー音色はチップ全体で1つだけです。鳴っているユーザー音色の音は、すべて同じパッチを共有します。これは不具合ではなく YM2413 の構造です。

### 3. 音色番号

音色番号を選ぶだけで、内蔵音色とユーザー音色を行き来できます。

| 音色番号 | 音色 |
| --- | --- |
| @0 / @2 / @3 / @4 / @5 / @6 | Piano / Violin / Flute / Clarinet / Oboe / Trumpet |
| @9 / @10 / @12 / @14 / @16 | Organ / Guitar / Electric Bass / Harpsichord / Vibraphone |
| @23 / @24 / @33 / @48 | Synth Bass / Synthesizer / Wood Bass / Horn |
| @63 ～ @127 | ユーザー音色 |

表にない番号は選べません。MIDI のプログラムチェンジやオートメーションで届いても、今の音色のまま変わりません。プログラムチェンジの番号（0 ～ 127）は、そのまま音色番号になります。

- **内蔵音色**を選んでいる間は、TUNING と VOICE MODE 以外が灰色になり、触れません。値は、その音色の中身を表示しています。
- **ユーザー音色**では、すべての項目を編集できます。各項目の意味は「4. ユーザー音色の項目」を見てください。
- **COPY / PASTE** で音色を写せます。内蔵音色を COPY し、ユーザー音色へ PASTE すれば、内蔵音色を元に音作りを始められます。
- YM2413 のユーザー音色はチップ全体で1組だけです。別のユーザー音色へ切り替えると、鳴っているユーザー音色の音も変わります。

#### TUNING（両方に共通）

| 項目 | 範囲 | 効果 |
| --- | ---: | --- |
| ピッチ (PITCH) | 410 ～ 459 Hz | A4 の周波数です。MSX-MUSIC の CALL PITCH に当たります。初期値は 440 です。 |
| トランスポーズ (TRANSPOSE) | -12799 ～ +12799 cent | 移調です。100 で半音、1200 で1オクターブ。CALL TRANSPOSE に当たります。スライダーは ±2400 を半音刻みで動かします。細かい値は数値欄かホイールで入れてください。 |
| ピッチホイールレンジ (PITCH WHEEL RANGE) | 0 ～ 12 semitone | MIDI ピッチベンドの幅です。 |

YM2413 の音程は 9bit の F-Number で決まるため、実際の音程には数 cent の誤差があります。鳴らせる高さ（ノート番号 0 ～ 114 相当）を Transpose で超えた音は、オクターブ単位で折り返します。

#### 発音モード / VOICE MODE（両方に共通）

- **POLY**: 9音まで重ねて鳴らせます。初期値です。
- **MONO**: 1音だけ鳴ります。次の音が来ると、前の音は余韻ごと止まります。後の音を離しても、押したままの前の音には戻りません。1トラックで1音ずつ鳴らす、MSX の演奏に近い使い方に向きます。

切り替えはオートメーションもでき、曲やプリセットに保存されます。

#### 画面の操作

- 数値欄: 押して数字を入れ、Enter で確定、Esc で取り消し、Tab で次の欄へ移ります。
- スライダー: ドラッグ、ホイール（1ずつ）、Shift + クリック（1ずつ）。左が最小、右が最大です。
- 音色名の変更: ユーザー音色の名前欄を右クリックするか、一覧の最後の「音色名を変更...」を選びます。14文字までです。
- 保存ボタン: プリセット（.vstpreset、全ユーザー音色を含む）の読み込みと保存、画面の大きさ（1x / 2x）と、表示言語（EN / JA）の変更ができます。言語は曲ではなく Windows のユーザーごとに覚え（レジストリの `HKEY_CURRENT_USER\Software\VST2413`）、選ぶまでは Windows の表示言語に従います。

旧版の VST2413P / VST2413S とは別のプラグインです。旧版を使った曲は、自動では切り替わりません。また、ブロックの決め方を YM2413 の標準に合わせたため、同じ設定でも旧版とは響きが少し違うことがあります。

### 4. ユーザー音色の項目

画面の数値は 0.0 ～ 1.0 の正規化値ではなく、原則として YM2413 のレジスタ値で表示されます。数値欄へ直接入力することもできます。表の項目名は日本語表示のもので、括弧内は英語表示の名前か略号です。

#### MODULATOR だけの項目

| パラメータ | 範囲 | 効果 |
| --- | ---: | --- |
| トータルレベル (TL) | 0 ～ 63 | MODULATOR のレベル。`0` で変調が最も強く、`63` で最も弱くなります。小さいほど明るく複雑、大きいほど丸く正弦波に近い音になります。 |
| フィードバック (FB) | 0 ～ 7 | MODULATOR の自己フィードバック。大きくすると倍音やざらつきが増えます。 |

TL と FB は MODULATOR だけにある項目です。TL はプラグイン全体の出力ボリュームではありません。

#### MODULATOR / CARRIER 共通パラメータ

| パラメータ | 範囲 | 効果 |
| --- | ---: | --- |
| エンベロープタイプ (EG-TYPE) | 0 / 1 | `0` は減衰音向け、`1` は鍵盤を押している間の持続音向けです。 |
| マルチプルレベル (MUL) | 0 ～ 15 | オペレータの周波数倍率。MUL の組み合わせが倍音構成を大きく変えます。 |
| アタック (AR) | 0 ～ 15 | 立ち上がり速度。`15` が最速です。小さすぎると発音が非常に遅くなります。 |
| ディケイ (DR) | 0 ～ 15 | アタック後に SL まで下がる速度。大きいほど速く減衰します。 |
| サスティン (SL) | 0 ～ 15 | ディケイ後の減衰量。`0` が最も大きな音量、`15` が最も小さな音量です。 |
| リリース (RR) | 0 ～ 15 | ノートオフ後の減衰速度。大きいほど速く消えます。 |
| キーレイトスケーリング (KSR) | 0 / 1 | `1` にすると音域によってエンベロープ速度が変化します。高音側を速くしたいときに使います。 |
| キーレベルスケール (KSL) | 0 ～ 3 | 高音域ほどレベルを減衰させます。大きいほど効果が強くなります。 |
| トレモロ (AMP-MOD) | OFF / ON | チップ内蔵 LFO による音量の揺れを有効にします。 |
| ビブラート (VIBRATO) | OFF / ON | チップ内蔵 LFO による音程の揺れを有効にします。 |
| ディストーション (DISTORTION) | OFF / ON | DM / DC ビットによる半波整流波形を選びます。一般的な distortion エフェクトではありません。M と C で別々に設定できます。 |

MUL のレジスタ値と実際の倍率は、順に `1/2, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 12, 12, 15, 15` です。

### 5. 最初の音を作る

まず次の値から始めると、音が出る状態で各パラメータの効果を確認できます。これは YM2413 の公式プリセットではなく、調整用の出発点です。

| 区分 | 設定 |
| --- | --- |
| MODULATOR のみ | TL `32`、FB `2` |
| MODULATOR | EG `1`、MUL `1`、AR `15`、DR `4`、SL `8`、RR `5` |
| CARRIER | EG `1`、MUL `1`、AR `15`、DR `4`、SL `4`、RR `5` |
| DETAIL | KSR `0`、KSL `0`、トレモロ・ビブラート・ディストーション OFF |

そこから次の順で触ると変化を理解しやすくなります。

1. CARRIER の AR / DR / SL / RR で音量の形を決めます。
2. TL を下げ、MODULATOR の変調量を増やします。
3. MODULATOR の MUL を変えて倍音の位置を動かします。
4. FB を上げて硬さを加えます。
5. AM / VIB、必要なら DISTORTION を加えます。

音が出ないときは、まず CARRIER の AR を `15`、SL を `0` ～ `8`、MUL を `1` に戻してください。高い TL は変調を弱めますが、CARRIER 自体を消音する値ではありません。

### 6. オートメーションと保存

パラメータは Cubase のオートメーション対象です。トラックのオートメーションレーンから対象パラメータを選び、書き込みまたは描画します。プラグインの状態は、全ユーザー音色を含めて Cubase プロジェクトおよびホストのプリセットへ保存されます。

ユーザー音色の項目を動かすと、その時点で鳴っているユーザー音色の全ボイスが同じ変更を受けます。独立した音色が同時に要るときは、インスタンスを分けてください。

### 7. VST2413R — リズム音源

![VST2413R の画面](assets/screen-r.png)

VST2413R には音色パラメータがありません。次の MIDI ノートを送って演奏します。画面の `VOICE MODE` で `POLY` / `MONO` を切り替えます。`POLY`（初期値）では音が重なります。`MONO` では新しい音が鳴っている音を余韻ごと止め、常に 1 音だけが鳴ります。

| MIDI note | GM 名の目安 | YM2413 の音 |
| ---: | --- | --- |
| 36 | Bass Drum 1 | KICK |
| 38 | Acoustic Snare | SNARE |
| 42 / 44 | Closed / Pedal Hi-Hat | HAT |
| 43 (G1) | High Floor Tom | TOM |
| 45 (A1) | Low Tom | TOM |
| 47 (B1) | Low-Mid Tom | TOM（標準の高さ） |
| 48 (C2) | High Mid Tom | TOM |
| 50 (D2) | High Tom | TOM |
| 49 / 51 | Crash / Ride Cymbal | CYMBAL |

同じ欄に複数ノートがあるものは、YM2413 上では同じドラム音を鳴らします。音程差があるのはタムだけです。高さは `TOM MODE` で選びます。画面のパッドをクリックしても音が鳴ります。TOM は下段の番号を別々に鳴らせます。画面右上の `1x` / `2x` で大きさを変えられます。ベロシティは各ドラムの音量に反映されます。Cubase の Drum Editor か、上記ノートへ割り当てたパッドを使うと扱いやすくなります。

| TOM MODE | 43 | 45 | 47 | 48 | 50 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `5 TOMS`（初期値） | 159 Hz | 187 Hz | 212 Hz | 240 Hz | 283 Hz |
| `3 TOMS` | 159 Hz | 159 Hz | 212 Hz | 212 Hz | 283 Hz |

`TOM MODE` と `VOICE MODE` はオートメーションでき、曲やプリセットに保存されます。

旧版（1.0.0）の VST2413R で作った曲は、そのまま開けます。ただし旧版ではタムがどれも 47 の高さで鳴っていたため、43 と 50 のタムは高さが変わります。45 と 48 は、旧版では鳴らなかった番号です。

### 8. 参考資料について

本ガイドの説明文と表は、このプラグインの実装および YM2413 の動作を基に独自に記述しています。外部資料の文章・図・表は転載していません。

- Yamaha, *YM2413 OPLL Applications Manual*
- Mitsutaka Okazaki, `emu2413`（本リポジトリの `source/emu2413/`）

---

## English

### 1. Getting started

The package contains two mono-output VST3 instruments that emulate the YM2413 (OPLL).

| Plug-in | Use it to |
| --- | --- |
| VST2413 | Play melodies and basses with presets and user patches (sections 2–6) |
| VST2413R | Play the YM2413 drums (section 7) |

Create an instrument track in Cubase, select one of them, and play it from a keyboard, MIDI controller, or MIDI part.

In VST2413, up to nine notes sound at once (when VOICE MODE is POLY); a tenth note takes over a voice that is already sounding. The output is mono, so use Cubase panning, chorus, delay, or reverb for stereo placement and space.

### 2. The minimum YM2413 model

The YM2413 is a two-operator FM synthesizer.

- The **MODULATOR (M)** mainly creates harmonic content and hardness.
- The **CARRIER (C)** mainly creates the audible level and amplitude contour.

Start by shaping the volume contour with the CARRIER, then change timbre with MODULATOR LEVEL, MUL, envelope, and FEEDBACK. VST2413 offers the 15 chip presets and user patches equivalent to the eight-byte user patch.

The YM2413 has only one user patch for the entire chip. Accordingly, all sounding user-patch notes share the same patch. This is part of the hardware model, not a plug-in fault.

### 3. Program numbers

Choose a program number to move between the built-in presets and user patches.

| Program | Tone |
| --- | --- |
| @0 / @2 / @3 / @4 / @5 / @6 | Piano / Violin / Flute / Clarinet / Oboe / Trumpet |
| @9 / @10 / @12 / @14 / @16 | Organ / Guitar / Electric Bass / Harpsichord / Vibraphone |
| @23 / @24 / @33 / @48 | Synth Bass / Synthesizer / Wood Bass / Horn |
| @63–@127 | User patches |

Other numbers cannot be selected; a program change or automation value that names one is ignored. MIDI program change numbers (0–127) are the program numbers themselves.

- While a **preset** is selected, everything except TUNING and VOICE MODE is greyed out and shows the contents of that preset.
- **User patches** are fully editable. See "4. User patch parameters".
- **COPY / PASTE** copies a tone. Copy a preset and paste it into a user patch to use it as a starting point.
- The chip holds one user patch, so switching user patches also changes user-patch notes that are still sounding.

| TUNING | Range | Effect |
| --- | ---: | --- |
| Pitch | 410–459 Hz | Frequency of A4, like CALL PITCH in MSX-MUSIC. Default 440. |
| Transpose | -12799 to +12799 cents | Like CALL TRANSPOSE. The slider covers ±2400 in semitones; type or use the wheel for finer values. |
| Pitch Wheel Range | 0–12 semitones | Range of MIDI pitch bend. |

The F-number has 9 bits, so actual pitch can be off by a few cents. Notes transposed beyond the playable range (note 0–114) are folded back by octaves.

**VOICE MODE** applies to presets and user patches alike. **POLY** (default) plays up to nine notes. **MONO** plays one: a new note cuts the previous one including its release tail, and releasing it does not return to an older note that is still held. The mode can be automated and is saved with the project and presets.

Right-click the tone name to rename a user patch. The disk button loads and saves presets and changes the editor size (1x / 2x) and language (EN / JA). The language is remembered per Windows user (registry `HKEY_CURRENT_USER\Software\VST2413`), not in the project; until you choose one, it follows the Windows display language. This is a separate plug-in from the older VST2413P / VST2413S: projects using those are not migrated, and the same settings can sound slightly different because VST2413 uses the chip's standard block assignment.

### 4. User patch parameters

Displayed values are generally YM2413 register values, not normalized 0.0-to-1.0 values. Values can also be typed into the text fields.

#### MODULATOR-only parameters

| Parameter | Range | Effect |
| --- | ---: | --- |
| Total Level (TL) | 0–63 | MODULATOR level. `0` gives the strongest modulation; `63` gives the weakest. Lower values are brighter and more complex, while higher values approach a rounder sine-like sound. |
| Feedback (FB) | 0–7 | MODULATOR self-feedback. Higher values add harmonics and roughness. |

TL and FB exist only for the MODULATOR. TL is not the plug-in output volume.

#### MODULATOR / CARRIER parameters

| Parameter | Range | Effect |
| --- | ---: | --- |
| Envelope Type (EG) | 0 / 1 | `0` suits decaying sounds; `1` suits sounds sustained while a key is held. |
| Multiple (MUL) | 0–15 | Operator frequency multiplier. The M/C combination strongly changes harmonic content. |
| Attack (AR) | 0–15 | Attack rate. `15` is fastest; very low values can make a note rise extremely slowly. |
| Decay (DR) | 0–15 | Rate from the attack peak toward SL. Higher values decay faster. |
| Sustain Level (SL) | 0–15 | Attenuation after decay. `0` is loudest and `15` is quietest. |
| Release (RR) | 0–15 | Rate after note-off. Higher values release faster. |
| Key Rate Scaling (KSR) | 0 / 1 | Makes envelope rate depend on keyboard range. Use it for faster high notes. |
| Key Level Scaling (KSL) | 0–3 | Attenuates higher notes; larger values give a stronger effect. |
| Tremolo (AM) | OFF / ON | Enables amplitude movement from the chip LFO. |
| Vibrato (VIB) | OFF / ON | Enables pitch movement from the chip LFO. |
| Distortion | OFF / ON | Selects half-wave rectification through the DM/DC bits. It is not a conventional distortion effect. M and C are independent. |

MUL register values correspond to `1/2, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 12, 12, 15, 15`.

### 5. Creating a first sound

These values provide an audible starting point for exploring the controls. They are not an official YM2413 preset.

| Section | Settings |
| --- | --- |
| MODULATOR only | TL `32`, FB `2` |
| MODULATOR | EG `1`, MUL `1`, AR `15`, DR `4`, SL `8`, RR `5` |
| CARRIER | EG `1`, MUL `1`, AR `15`, DR `4`, SL `4`, RR `5` |
| DETAIL | KSR `0`, KSL `0`, tremolo, vibrato, and distortion OFF |

Then work in this order:

1. Shape level with CARRIER AR / DR / SL / RR.
2. Lower TL to increase MODULATOR strength.
3. Change MODULATOR MUL to move the harmonics.
4. Raise FB to add hardness.
5. Add AM / VIB and, if desired, DISTORTION.

If no sound is produced, restore CARRIER AR to `15`, SL to `0`–`8`, and MUL to `1`. A high TL reduces modulation but does not mute the CARRIER itself.

### 6. Automation and saving

Parameters are available to Cubase automation. Select a parameter on a track automation lane, then write or draw its movement. Plug-in state, including every user patch, is stored in the Cubase project and host presets.

Automating user-patch parameters changes every user-patch voice that is sounding. Use separate plug-in instances when you need independent patches at the same time.

### 7. VST2413R — rhythm instrument

VST2413R has no sound parameters. Trigger it with the MIDI notes below. `VOICE MODE` selects `POLY` or `MONO`. In `POLY` (the default), hits ring together. In `MONO`, each hit stops the one still ringing, so only one drum sounds at a time.

| MIDI note | Approximate GM name | YM2413 sound |
| ---: | --- | --- |
| 36 | Bass Drum 1 | KICK |
| 38 | Acoustic Snare | SNARE |
| 42 / 44 | Closed / Pedal Hi-Hat | HAT |
| 43 (G1) | High Floor Tom | TOM |
| 45 (A1) | Low Tom | TOM |
| 47 (B1) | Low-Mid Tom | TOM (standard pitch) |
| 48 (C2) | High Mid Tom | TOM |
| 50 (D2) | High Tom | TOM |
| 49 / 51 | Crash / Ride Cymbal | CYMBAL |

Multiple notes in one row trigger the same YM2413 drum. Only the toms differ in pitch, as set by `TOM MODE`. Clicking a pad also plays it, with a separate key for each tom note, and `1x` / `2x` at the top right sets the editor size. Velocity controls the corresponding drum level. Cubase Drum Editor or pads assigned to the listed notes are the easiest way to play it.

| TOM MODE | 43 | 45 | 47 | 48 | 50 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `5 TOMS` (default) | 159 Hz | 187 Hz | 212 Hz | 240 Hz | 283 Hz |
| `3 TOMS` | 159 Hz | 159 Hz | 212 Hz | 212 Hz | 283 Hz |

`TOM MODE` and `VOICE MODE` can be automated and are saved with the project and presets.

Projects made with the older VST2413R (1.0.0) still open. Every tom used to sound at the pitch of note 47, so toms on 43 and 50 now differ in pitch. Notes 45 and 48 were silent in the older version.

### 8. References

The explanations and tables in this guide were independently written from the plug-in implementation and YM2413 behavior. No third-party prose, diagram, or table is reproduced.

- Yamaha, *YM2413 OPLL Applications Manual*
- Mitsutaka Okazaki, `emu2413` (`source/emu2413/` in this repository)
