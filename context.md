# context.md — Cardputer ADV + CamS3-5MP デジカメ

最終更新: 2026-12-25

## ライブビュー要件（最新）

- 接続はGrove HY2.0-4Pケーブル1本のみ。追加GPIO配線・EXT端子配線は禁止。
- Wi-Fiは使用しない。
- Cardputer ADVの240×135画面へライブビューを表示する。
- 初期目標は19 FPS。実機で安定後に25 FPSを検討する。
- 写真・動画はCamS3-5MPのmicroSDへ保存し、/CAMM/ 以下に整理する。

## ハードウェアと配線

### Cardputer ADV
- ESP32-S3 Stamp-S3A
- Grove: 黒=GND、赤=5V、黄=G2、白=G1
- UART RX=GPIO2 (G2/黄)、TX=GPIO1 (G1/白)
- 画面: 240×135。PSRAMなし。

### Unit CamS3-5MP (U174-B)
- ESP32-S3-WROOM-1-N16R8、Flash 16MB、OPI PSRAM 8MB
- カメラ: PY260、JPEG、最大2592×1944
- Grove: 黒=GND、赤=5V、黄=G20 (TX/USB D+)、白=G19 (RX/USB D-)
- UART TX=GPIO20 (G20/黄)、RX=GPIO19 (G19/白)
- G19/G20はネイティブUSB端子と共用。Grove UART使用中はUSB書き込み・USB CDCと同時利用しない。
- microSD: CS=G9、MOSI=G38、CLK=G39、MISO=G40

### Grove接続
- 黄: CamS3 TX → Cardputer RX
- 白: Cardputer TX → CamS3 RX
- 黒: 共通GND
- 赤: 5V。複数の5V電源を直結しない。電源構成を確認する。

## 既存の本番コード

codeブランチ:
- CamS3-5MP/src/main.cpp: UART 115200でPING/PONGとCAPTURE、JPEGをSD保存、/LOG.CSVへ記録。
- CardputerADV/src/main.cpp: PキーでPING、SpaceキーでCAPTURE。

## Grove UARTライブビュー試作

codeブランチに以下を追加:
- CamS3-5MP/uart_liveview_test/
- CardputerADV/uart_liveview_test/
- UART_LIVEVIEW_TEST.md

試作仕様:
- Grove UARTのみ、Wi-Fiなし、追加配線なし。
- UART初期値2,000,000 baud。
- CamS3はQVGA 320×240 JPEGを撮影し、PSRAMフレームバッファを使う。
- CardputerはJPEGを受信し、240×135へ縮小・中央クロップ表示する。
- Cardputerが1フレームごとにFを要求し、CamS3が12バイトヘッダーとJPEGデータを返すストップ&ウェイト方式。
- ヘッダーはlittle-endianでmagic=0x314D4143、sequence、JPEG length (uint32各1つ)。
- 最大JPEG受信サイズは60KiB。
- 19 FPSは目標であり、実測前の保証値ではない。
- 試作コードは本番コードと分離し、写真・動画保存はまだ実装していない。

未検証事項:
- UART 2Mbpsの実機安定性と平均JPEGサイズ。
- Cardputerの60KiBバッファ確保、M5GFX drawJpg API、JPEGデコード性能。
- 両PlatformIO環境のビルド成功。
- 19 FPSの実測。

## 保存予定

- 写真: /CAMM/PHOTO/
- 動画: /CAMM/VIDEO/
- 写真はJPEG。動画形式は未確定で、MJPEG系を候補とする。
- ライブビューとSD保存を同時に行う場合、カメラフレームバッファの所有権とSDアクセスを管理する。

## 開発順序

1. Grove UART 2Mbps疎通
2. JPEG単フレーム転送
3. CardputerでJPEG表示
4. 連続ライブビューで19 FPS測定
5. 画質・ボーレート・バッファを調整
6. 写真保存をCAMM/PHOTOへ統合
7. 動画記録・再生をCAMM/VIDEOへ追加

## 参考資料

- Cardputer-Adv: https://docs.m5stack.com/ja/core/Cardputer-Adv
- M5Cardputer: https://github.com/m5stack/M5Cardputer
- CamS3-5MP: https://docs.m5stack.com/en/unit/Unit_CamS3-5MP
- CamS3-5MP Arduino: https://docs.m5stack.com/ja/arduino/m5unitcams3_5mp/program

## ステータス

- [x] Grove UARTライブビュー試作コード追加
- [ ] PlatformIOビルド
- [ ] UART 2Mbps実機テスト
- [ ] JPEG単フレーム転送
- [ ] CardputerでのJPEG表示
- [ ] 19 FPS実測
- [ ] 写真・動画保存と再生の統合
