# context.md — Cardputer ADV + CamS3-5MP デジカメ

最終更新: 2026-12-25

## 1. プロジェクト概要

Cardputer ADVを操作端末、M5Stack Unit CamS3-5MP (SKU: U174-B) をカメラ本体として使う、Grove UART接続のデジカメを作る。

当面はクラウド連携やWi-Fi配信を実装せず、撮影・microSD保存・撮影結果通知までのローカル動作を優先する。

## 2. ハードウェア

### Cardputer ADV

- MCU: ESP32-S3系 (Stamp-S3A)
- Grove HY2.0-4P:
  - 黒: GND
  - 赤: 5V
  - 黄: G2
  - 白: G1
- GroveのG1/G2はCardputer各世代で共通に使える拡張端子。
- UARTのGPIO割り当てはソフトウェア側で設定する。

### Unit CamS3-5MP (U174-B)

- MCU: ESP32-S3-WROOM-1-N16R8
- Flash: 16MB / PSRAM: 8MB (OPI)
- カメラ: PY260、最大2592×1944、JPEG
- microSDスロット搭載
- Grove HY2.0-4P:
  - 黒: GND
  - 赤: 5V
  - 黄: G20 (UART TX / USB D+)
  - 白: G19 (UART RX / USB D-)
- G19/G20はネイティブUSB端子と共用。Grove UART使用中はUSB書き込み・USBシリアルと同時利用できない前提で設計し、書き込み時はUSB接続へ戻す。
- microSD SPI: CS=G9, MOSI=G38, CLK=G39, MISO=G40
- カメラはPY260。旧CamS3 (OV2640) 向けコードをそのまま流用しない。

## 3. Groveケーブル接続とUART方向

Groveケーブルは同じ色の信号線同士を接続するため、UART方向は次のように割り当てる。

| Cardputer ADV | CamS3-5MP | 役割 |
|---|---|---|
| G2 (黄) | G20 (黄) | Cardputer RX ← CamS3 TX |
| G1 (白) | G19 (白) | Cardputer TX → CamS3 RX |
| GND (黒) | GND (黒) | 共通GND |
| 5V (赤) | 5V (赤) | Groveの電源線 |

重要: GPIO番号だけでTX/RXを固定しない。Cardputer側UART初期化では、G2をRX、G1をTXに割り当てる。CamS3側はG20をTX、G19をRXとして使う。両側のUART設定と実機の信号方向は、最初に通信テストで確認する。

電源はUSB給電なども含め、接続機器の電源構成を確認してから使用する。複数電源から5Vを同時に供給しない。

## 4. 最初の実装目標

最小構成を段階的に作る。

1. Grove UARTでCardputerからCamS3へ `PING` を送る。
2. CamS3が `PONG` を返す。
3. Cardputerから `CAPTURE` を送る。
4. CamS3がカメラでJPEGを取得し、microSDへ保存する。
5. CamS3が `OK,<ファイル名>` または `ERROR,<理由>` を返す。
6. Cardputer画面に撮影結果を表示する。

### 暫定通信プロトコル

テキスト行形式。各メッセージ末尾は改行 (`\n`)。

- Cardputer → CamS3: `PING\n`
- CamS3 → Cardputer: `PONG\n`
- Cardputer → CamS3: `CAPTURE\n`
- CamS3 → Cardputer: `OK,/IMG_000001.JPG\n`
- CamS3 → Cardputer: `ERROR,CAMERA_INIT\n` など

ボーレート、タイムアウト、ファイル名規則、エラーコードの詳細は実装時に確定する。現時点では暫定仕様。

## 5. ソフトウェア方針

- Cardputer ADV側: M5Cardputerライブラリ等を使い、キー入力・画面表示・UART通信を担当。
- CamS3-5MP側: Arduino-ESP32 3.x系を基本候補とし、PSRAMをOPI設定にする。カメラはPY260対応の公式定義を使用する。
- カメラ画像はJPEGで扱う。5MP RGB565のフレーム全体はPSRAM容量を超えるため避ける。
- まずUART疎通を単独確認し、その後にカメラ初期化、SD保存、Cardputer UIを順番に統合する。
- コードはコード用ブランチで管理する。設計資料・調査メモ・このcontext.mdはcontextブランチで管理する。

## 6. 今回は後回しにすること

- EzDataクラウド連携
- Wi-Fiライブ配信
- OTA更新
- タイムラプス
- 画像のCardputerへの転送・表示

まずは撮影命令とSD保存の安定動作を完成させる。必要になった段階で追加する。

## 7. 既知の注意点・未確認事項

- CamS3-5MPのG19/G20はUSBと共用。USB書き込みとGrove UARTを同時使用しない。
- Groveの赤線は5V。UART信号はESP32-S3のGPIO信号であり、5Vロジックではない。
- UARTのボーレート・安定性・実際の配線動作は実機未確認。
- Cardputer ADVとCamS3-5MPをGroveケーブルで接続した状態での電源供給方法・消費電流・起動安定性は実機確認する。
- カメラのハードウェアリビジョンによって必要なカメラライブラリ/バイナリが異なる可能性がある。CamS3-5MPの公式ガイドに従って識別する。
- CamS3-5MPの固定焦点は約0.6m。撮影対象との距離に注意する。
- 人が写る場所で撮影する場合は、撮影していることを伝えるなどプライバシーに配慮する。

## 8. 参考資料

- Cardputer-Adv公式: https://docs.m5stack.com/ja/core/Cardputer-Adv
- M5Cardputerライブラリ: https://github.com/m5stack/M5Cardputer
- CamS3-5MP公式: https://docs.m5stack.com/en/unit/Unit_CamS3-5MP
- CamS3-5MP Arduinoガイド: https://docs.m5stack.com/ja/arduino/m5unitcams3_5mp/program
- CamS3-5MP microSDサンプル: https://docs.m5stack.com/ja/arduino/m5unitcams3_5mp/microsd
- CamS3-5MP Web CAMサンプル: https://docs.m5stack.com/ja/arduino/m5unitcams3_5mp/web_cam

## 9. ステータス

- [x] GitHubリポジトリ作成
- [x] contextブランチ作成
- [x] ハードウェア資料の要点整理
- [ ] UART PING/PONG実機テスト
- [ ] CamS3-5MPのカメラ初期化テスト
- [ ] JPEGのmicroSD保存テスト
- [ ] Cardputerからの撮影制御
- [ ] 撮影完了・エラー表示
