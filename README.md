# Realball v2 — XIAO nRF52840 Plus / ZMK

21キー×左右のEC電極、XIAO nRF52840 Plus、右手にはPAW3395を接続した構成に対応したFWです。　　
ZMKのsplit構成で、**右手がcentral、左手がperipheral**です。PCとのUSB・Bluetooth接続、ZMK Studioは右手を使用します。

このフォークでは、デフォルトのキーマップ配置のまま、記号キーを [jpkeysforuslayout](https://github.com/koorayworks/zmk-behavior-jpkeysforuslayout) で変換し、JIS配列のホストでもUS配列の意図どおりの記号が出るようにしています（BASEの `;:` `'"` とSYMBOLSレイヤの記号。`! # $ % -` はJISでも同じためそのまま）。

このリポジトリはZMKの設定とRealballのshieldを提供します。`zephyr/module.yml` でshieldを登録し、`config/west.yml` で [EC走査と電池測定](https://github.com/nykxx/zmk-module-ecscan) と [PAW3395ドライバー](https://github.com/nykxx/zmk-paw3395-driver) を取り込みます。

## 左右の拡張端子

[build.yaml](build.yaml) の各手の `shield` 欄で接続機器を選びます。右手のPAW3395を外すときは右の欄を `realball_right` にします。その場合は `west.yml` の `zmk-paw3395-driver` も省けます。

| 構成 | 左手のshield | 右手のshield |
| --- | --- | --- |
| 標準（右のSPIにPAW3395） | `realball_left` | `realball_right realball_paw3395` |
| 左右ともECのみ | `realball_left` | `realball_right` |

### J2・J3のピン配置

コントローラー基板には、外部機器用の端子が2つあります。位置は基板のシルク（`J2`・`SPI`、`J3`・`I2C`）で確認できます。ピン配置は左右の手で共通で、電源と信号はどちらも3.3Vです。

| 端子 | 想定する用途 | コネクタ |
| --- | --- | --- |
| J2 | SPI機器（標準構成では右手のPAW3395） | 10極・0.5mmピッチのFFC/FPCコネクタ（Hirose FH12-10S-0.5SH、下接点） |
| J3 | I²C機器 | 4ピン・2.54mmピッチのピンヘッダ |

**J2（SPI）**: 部品面を上、ケーブルの差込口を手前にして見たとき、左端が1番です。

```text
   1    2    3    4    5    6    7    8    9   10
  3V3  PWR  GND  IRQ  SCK MOSI MISO  CS   NC  GND
            （手前側がケーブルの差込口）
```

| ピン | 信号 | nRF52840のピン | 説明 |
| --- | --- | --- | --- |
| 1 | 3V3 | - | 3.3V電源。常時出力 |
| 2 | PWR_EN# | P1.15 | 接続機器側の電源スイッチの制御。LOWでON |
| 3 | GND | - | |
| 4 | IRQ | P1.01 | 機器からの割り込み（PAW3395ではMOTION） |
| 5 | SCK | P1.03 | SPIクロック |
| 6 | MOSI | P1.07 | キーボード → 機器 |
| 7 | MISO | P1.05 | 機器 → キーボード |
| 8 | CS | P0.19 | SPIチップセレクト |
| 9 | NC | - | 未接続 |
| 10 | GND | - | |

**J3（I²C）**: 部品面のシルクの `GND` / `3V3` / `SDA` / `SCL` がそのままピンの並びです。

| ピン | 信号 | nRF52840のピン | 説明 |
| --- | --- | --- | --- |
| 1 | GND | - | |
| 2 | 3V3 | - | 3.3V電源。常時出力 |
| 3 | SDA | P0.04 | I²Cデータ |
| 4 | SCL | P0.05 | I²Cクロック |

- **J2のケーブルは、通電前に1番同士がつながることをテスターで確認してください。** ケーブルの接点面（同一面／逆面）やコネクタの向きによっては並びが逆になり、1番の3V3が10番のGNDとショートします。
- J3のI²Cプルアップ抵抗は、基板の標準構成では実装していません。プルアップ付きのモジュールを使うか、SDA・SCLをそれぞれ3V3へプルアップしてください。

### ファームウェアでの割り当て

ベースとなるshield(`realball`)は拡張用であるSPI・I²Cを無効にし、J2のPWR_EN#をHIGH（OFF）に保ちます。使う機器に合わせて、その手の `config/realball_left.overlay` または `config/realball_right.overlay`（なければ作成）で設定します。

- **J2をSPIで使う場合**: 標準ではPAW3395を使用するので、追加のshield（[`realball_paw3395`](boards/shields/realball_paw3395/realball_paw3395.overlay)）を使います。ほかの機器では、その設定を参考に `&spi2` とピンを割り当てます。PWR_EN#を機器側で制御する場合は、`/delete-node/ &realball_ext_power_off;` で既定のGPIO出力を解放します。
- **J3をI²Cで使う場合**: `&xiao_i2c` を有効にして、接続機器の子ノードを追加します。XIAOの既定のpinctrlがJ3のSDA・SCLに対応しています。
- 信号線は、SPI・I²Cの代わりにGPIOとしても割り当てられます。

## キーの番号

このREADMEでは、キーを基板のSW番号（左SW1〜SW21、右SW1〜SW21）で示します。左右は鏡像で、どちらも上段の一番内側がSW1、一番外側がSW6です。中段はSW7〜SW12、下段はSW13〜SW18、親指側は内側からSW19〜SW21です。

![SW番号とBASEレイヤのキー](docs/switch-map.svg)

各キーの下段は[初期キーマップ](config/realball.keymap)のBASEレイヤです。`*` のSpaceは、長押しでスクロールになります。図は初期キーマップのもので、キーマップを変更しても更新されません。

## 書き込み

[ビルド](#ビルド)で生成した左右のUF2を使います。

- `realball_v2_xiao_left.uf2` → 左手側に書き込む
- `realball_v2_xiao_right.uf2` → 右手側に書き込む
- `realball_v2_xiao_settings_reset.uf2` → ペアリング・保存設定の全消去が必要なときに両方に書き込む。その後、左右それぞれに通常のUF2を書き込み直す

ブートローダードライブを開いて、対応するUF2をコピーします。コピーが終わると自動で再起動します。WindowsやMacで書き込みに失敗したと表示されることがありますが、ドライブが消えて自動で再起動していれば成功しています。

### キー操作でブートローダーに入る（通常の更新）

組み立て後はRESETボタンがケース内に隠れるため、通常はEXTRAレイヤの `&bootloader` で書き込みます。

1. 書き込む側のUSBをPCに接続します。
2. 左右のSW20を押したまま、左右どちらかのSW21を押してEXTRAに入ります。SW21を押していれば、SW20は離しても構いません。
3. 書き込む側の**上段の一番外側（SW6）**を押します。押した側だけがブートローダーに入り、ドライブが開きます。
4. UF2をコピーします。

左右とも更新するときは、**左手を先に**書き込みます。左手のキーは右手で処理されるため、左手の `&bootloader` は左右がBLEでつながっているときだけ使えます。右手を先に更新して問題が起きると、左手をキー操作でブートローダーに入れられなくなります。

ZMK Studioで `&bootloader` を消したり、EXTRAへの入り方を変えたりした場合は、変更後の配置で操作します。どちらの `&bootloader` も押せなくなると、通常はケースを開けてRESETボタンを押すまで書き換えられません。

### RESETボタンで入る

XIAOのRESETを素早く2回押すと、ブートローダーに入ります。組み立て前の初回の書き込みと、次の場合に使います。いずれもケースを開けるか、細い棒などでUSB端子用のケース穴の隙間からボタンを操作する必要があります。

- reset UF2を書き込んだ後。reset UF2はキー入力を受け付けないため、続けて書き込む通常UF2もRESETボタンで入ります。
- 起動しない、またはキー入力が効かないファームウェアを書き込んだとき。
- 左右がつながらず、左手の `&bootloader` が使えないとき。

以前のZMK構成とのペアリング情報が残って左右がつながらない場合は、**両手へreset UF2、その後それぞれの通常UF2**を順番に書き込み、PC側の古いペアリングも削除して接続し直します。resetはStudioキーマップ・調整値も消します。上のとおりRESETボタンが必要なので、先に[PCとのBLE接続](#pcとのble接続)の手順で解決できないか確認してください。

### PCとのBLE接続

左右間の無線が動いていて、PCとのペアリングに失敗するか接続直後に切れる場合は、PCとRealballの両方で対象の登録を消してからペアリングし直します。

1. PCのBluetooth設定から `Realball v2` を削除します。
2. 初期キーマップでは、左右のSW20を押したまま左SW21を押すとEXTRAに入ります。左SW21だけを押したまま、**右中段の内側から2〜6番目（右SW8〜SW12）**で対象のプロファイル0〜4を選び、**中段の一番内側（右SW7）**でそのプロファイルの登録を消します。プロファイルを切り替えたことがなければ0を選びます。
3. PCで `Realball v2` をペアリングします。USBを抜いて電池駆動で入力を確認します。USB給電しながら確認する場合は、EXTRAの**右上段の内側から3番目（右SW3）**でBLE出力を選びます。

右手のビルドでは、一部のPC用Bluetoothアダプターとの互換性対策として2 Mbps PHYを無効にしています。再ペアリングしても切断される場合は、[ZMKの接続トラブルシューティング](https://zmk.dev/docs/troubleshooting/connection-issues)を参照してください。

## キーマップとStudio

[初期キーマップ](config/realball.keymap) はUS配列のQWERTYです。

```text
TAB   Q W E R T    Y U I O P  BSPC
CTRL  A S D F G    H J K L ;  '
SHIFT Z X C V B    N M , . /  ESC
GUI   NUMBERS SPACE    ENTER SYMBOLS 右ALT
```

| レイヤ | 入り方 | 内容 |
| --- | --- | --- |
| NUMBERS | 左SW20を押している間 | 数字、矢印、Home/End、Page Up/Down、Delete |
| SYMBOLS | 右SW20を押している間 | 記号 |
| FUNCTIONS | 左右のSW20を同時に押している間 | F1〜F12、Caps Lock、Insert、Print Screen |
| MOUSE | ボールを動かす | マウスボタン |
| EXTRA | FUNCTIONS中に左右どちらかのSW21を押している間 | Bluetooth、出力切替、音量、トラックボール調整 |

- EXTRAに入った後は、SW21を押したままなら左右のSW20を離しても維持されます。右SW17でStudioをアンロック、左右それぞれの上段外端（SW6）でその側をブートローダーへ移します（[書き込み手順](#キー操作でブートローダーに入る通常の更新)）。
- AML(Auto Mouse Layer)を有効にしているので、ボールを動かすとMOUSEレイヤーが5秒間有効になり、右中段の外側3キー（BASEのL、;、'）が左・中・右クリックになります。クリックで10秒に延長されます。MOUSEレイヤー中は左のFを押している間、移動量が1/4になります。他のキーを押しても時間が切れるまでMOUSEは続きます。入力直後300msはAMLを抑えています。MOUSE中に最下段の左SW21または右側3キーを押すと、MOUSEを解除します。
- **SPACE（左SW19）を0.2秒以上押し続けている間、ボールでスクロールします。** MOUSE中も使えます。短く押すと空白です。文字入力の直後（150ms以内）に押した場合は、長く押しても空白になります。空白を連続入力するときは、一度押してすぐ押し続けます。
- スクロールを続ける場合は、EXTRAのスクロール切替（左SW8）を使います。
- PAW3395を外した構成では、SPACEは通常の空白キーです。

ZMK studioを使用する場合は、右手をUSB接続して [ZMK Studio](https://zmk.studio/) を開きます。
Studioの保存済みキーマップは `.keymap` の再ビルドより優先されます。ソースの配列へ戻す場合はStudioでリセットするか、必要な設定を控えてからreset UF2を使用してください。

## トラックボール設定

CPIなどのセンサー設定は [realball_paw3395.conf](boards/shields/realball_paw3395/realball_paw3395.conf) にあります。800 CPI、回転0度、X反転あり・Y反転なし、スクロール除数16、縦スクロール反転ありを初期値にしています。

`CONFIG_REALBALL_TRACKBALL_INVERT_X=y` でカーソルのX軸を反転しています。回転は0/90/180/270度、CPIは50〜26000の50刻み、スクロール除数は1〜64。反転・スクロール調整はファイルと物理キーの両方に対応します。

EXTRAの左上段は、外側から **ブートローダー / CPI− / CPI＋ / X反転 / Y反転 / 90度回転**。左中段は **スクロール速く / 遅く / 横反転 / 縦反転 / スクロール切替 / 設定保存**。左下段の外端が初期値へ戻すキーです。右SW19は押している間スクロールです。

以前のトラックボール設定を保存済みで、書き込み後もX軸が以前の向きの場合は、EXTRAで **左SW3（X反転）→ 左SW7（設定保存）** と押すと、他の調整値を維持して反転だけを保存できます。

`&rb_tb RB_SAVE` で右手のNVSに保存します。保存後1秒待ってから電源を切ってください。保存しない変更は再起動で戻ります。保存済み調整値がファイルより優先されるため、ファイルを変更した後は **初期値へ戻す → 設定保存** で反映します。スクロールモードのON/OFFは保存しません。

PAW3395は相対X/Yを報告します。Realballの入力プロセッサは回転、X/Y反転の順に適用し、スクロール中はホイール用の方向と除数を適用します。精密モードの1/4はカーソル移動に適用します。回転・座標反転・スクロールのビルド時設定は `CONFIG_REALBALL_TRACKBALL_*`、CPI・低電力モード・報告間隔は `CONFIG_PAW3395_*` です。

調整キーの番号は [trackball.h](include/dt-bindings/realball/trackball.h) にあります。Studioの保存済みバインディングは behavior 名 `trackball_adjust` と引数番号0〜12で解決します。調整値はNVSの `realball/trackball` に8バイトで保存します。CPIキーは±200、回転キーは `(X,Y)→(Y,-X)` です。PAW3395は既定で低電力モード・1mm lift cutoff・最大約125Hzの報告間隔です。

## ECの調整と電源

初期値は `config/realball.conf`。押下180/解放90カウント、放電10µs、MUX整定2µs、ROWからSAMPLEまで7µs、SAADC取得時間3µsです。**RP2040とADC条件が異なるので、実機で最適値を確認してください。**

感度やタイミングを変える場合は `realball.conf` の `CONFIG_EC_KSCAN_*` を編集して再ビルドします。起動時に基準値を校正するため、電源投入時はキーを離してください。測定の流れは[EC走査の仕組み](https://github.com/nykxx/zmk-module-ecscan/blob/main/docs/ec-scan.md)を参照してください。

EC走査がSAADCを専有し、XIAOの電池分圧も同じスレッドで測ります。標準のZephyr ADC/電池ドライバーを追加で有効にしないでください。残量は電圧からの概算です。充電電流選択P0.13はHIGH（内蔵充電器50mA）を維持します。

待機時は20ms間隔で全キーを走査し、フレーム間はアンプを停止します。PAW3395はMOTION割り込みで読み取ります。ECキーのSystem OFF復帰回路がないため、ZMKの深いスリープとsoft-offは無効です。長期間使わない場合は基板の電源スイッチを使用してください。電池持続時間は未測定です。

## ビルド

### GitHub Actions

pushすると [build.yml](.github/workflows/build.yml) が [build.yaml](build.yaml) の左手・右手・resetをビルドします。設定を変える場合はこのリポジトリをforkし、Actionsを有効にしてください。完了後、Actionsの実行結果から `firmware` をダウンロードして展開すると、3つのUF2が入っています。

ZMKは動作を確認したコミットに固定しています。更新するときは [west.yml](config/west.yml) の `zmk` の `revision` と、build.yml の `@` 以降を同じバージョンに変えてください。

### ローカル環境

Zephyr SDK **0.17.0**のARMツールチェーン、Python、west、CMake、Ninja、dtcを用意します。[ZMKのローカル環境手順](https://zmk.dev/docs/development/local-toolchain/setup/native)も参照してください。

専用の親ディレクトリにこのリポジトリをcloneし、その中で次を実行します。親ディレクトリがwest workspaceになります。

```sh
west init -l . --mf config/west.yml  # 初回のみ
west update
west zephyr-export
export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
export ZEPHYR_SDK_INSTALL_DIR=/path/to/zephyr-sdk-0.17.0

config_root=$PWD
cd ..
# 左手
west build -p -s zmk/app -d build/left -b xiao_ble//zmk -- \
  -DZMK_CONFIG="$config_root/config" -DZMK_EXTRA_MODULES="$config_root" \
  -DSHIELD=realball_left
# 右手
west build -p -s zmk/app -d build/right -b xiao_ble//zmk -S studio-rpc-usb-uart -- \
  -DZMK_CONFIG="$config_root/config" -DZMK_EXTRA_MODULES="$config_root" \
  -DSHIELD="realball_right realball_paw3395"
# reset
west build -p -s zmk/app -d build/reset -b xiao_ble//zmk -- \
  -DZMK_CONFIG="$config_root/config" -DZMK_EXTRA_MODULES="$config_root" \
  -DSHIELD=settings_reset
```

PAW3395を使わない右手は、右手の `-DSHIELD` を `realball_right` にします。UF2は親ディレクトリの `build/<left|right|reset>/zephyr/zmk.uf2` に出力されます。
