# M5-NAVI: M5Stack Core2向けGPS地図ビューアー

M5Stack Core2とGPSモジュールを使用したポータブル地図ビューアーです。国土地理院の地図タイルを表示し、リアルタイムGPS位置を地図上に表示できます。

## 主な機能

- **リアルタイム地図表示**: 国土地理院の高精度地図タイルを表示
- **GPS位置表示**: GPSモジュールで取得した現在位置をマーカー表示
- **タッチ操作**: M5Stack Core2のタッチスクリーンで操作
  - **ドラッグ**: 地図のパン（スクロール）
  - **スライダー**: ズームレベル調整（段階式）
  - **ボタン**: GPS追従の有効/無効
- **WiFi接続**: SDカードの設定ファイルから自動でWiFi接続
- **キャッシング**: ダウンロード済みの地図タイルをSDカードに保存して再利用

## 必要なハードウェア

- **M5Stack Core2** - メイン デバイス
- **M5Stack用GPSモジュール** - GPS データ取得用(https://docs.m5stack.com/ja/module/Module_GPS_v2.1)
- **SDカード** - WiFi設定と地図タイルキャッシュ用

## セットアップ手順

### 1. ハードウェアの準備

- M5Stack Core2にGPSモジュールを接続
- M5Stack Core2にSDカードを装着

### 2. SDカードの設定

SDカードのルートディレクトリに `wifi.txt` ファイルを作成します。

```
MyWiFiSSID
MyWiFiPassword
```

**フォーマット:**
- 1行目: WiFi SSID（最大32文字）
- 2行目: WiFi パスワード（最大64文字）
- `#` で始まる行はコメントとして無視されます

**サンプルファイル:**
リポジトリの `wifi.txt.sample` を参考にしてください。

### 3. ファームウェアの書き込み

```bash
# ビルド
python3 -m platformio run

# M5Stack Core2に書き込み
python3 -m platformio run --target upload
```

## 操作方法

### 画面要素

- **右側**: ズームスライダー（レベル 1-18）
- **右下**: WiFi接続状態インジケーター
- **中央**: GPS位置マーカー（白い円）
  - 青色: 高精度（HDOP < 3.0）
  - 赤色: 低精度（HDOP ≥ 3.0）

### タッチ操作

| 操作 | 動作 |
|------|------|
| ドラッグ | 地図をパン（スクロール） |
| スライダードラッグ | ズームレベル変更 |
| 左下ボタン | GPS追従 ON/OFF |
| 右下ボタン | （今後追加予定） |

## トラブルシューティング

### WiFiに接続しない場合

1. **SDカードに `wifi.txt` があるか確認**
   ```bash
   # シリアルコンソールのログを確認
   # "WiFi config file not found" と表示される場合は、ファイルがありません
   ```

2. **SSID/パスワードが正しいか確認**
   - 特殊文字は `utf-8` で保存してください
   - 前後の空白文字がないか確認

3. **SDカード初期化エラー**
   - SDカードをフォーマット（FAT32推奨）
   - SDカードの接点をクリーニング

### GPS信号を受信しない場合

1. **屋外で試す** - 衛星信号が必要です
2. **しばらく待つ** - 初回起動は数分要することがあります
3. **GPSモジュールの接続確認** - ケーブルが正しく接続されているか確認

### 地図が表示されない場合

1. **WiFi接続を確認** - WiFiインジケーターが点灯しているか確認
2. **シリアルコンソールのログ確認** - エラーメッセージを確認
3. **SDカードの空き容量確認** - 地図タイルキャッシュには数MB必要です

## ファイル構成

```
m5-navi/
├── src/
│   ├── main.cpp                  - メインプログラム
│   ├── wifi_config.h/cpp         - WiFi設定読み込み
│   ├── UIController.h/cpp        - タッチUI制御
│   ├── MapViewController.h/cpp    - 地図表示制御
│   ├── MarkerRenderer.h/cpp      - GPSマーカー描画
│   ├── gps_receiver.h/cpp        - GPS データ取得
│   ├── TileImage.h/cpp           - 地図タイル管理
│   └── ... その他
├── platformio.ini                - ビルド設定
├── wifi.txt.sample              - WiFi設定ファイルサンプル
└── README.md                     - このファイル
```

## 開発環境

- **Platform**: PlatformIO
- **ボード**: M5Stack Core2
- **フレームワーク**: Arduino
- **言語**: C++

## ライセンス

このプロジェクトはMITライセンスの下で公開されています。

## 参考リンク

- [M5Stack 公式サイト](https://m5stack.com/)
- [国土地理院 地図タイル](https://maps.gsi.go.jp/development/ichiran.html)
- [PlatformIO ドキュメント](https://docs.platformio.org/)
- [スイッチサイエンス 地理院タイルをM5Stack Core2に表示する方法](https://mag.switch-science.com/2021/09/01/m5stack-core2-maptile/)

## 技術詳細

実装の詳しい技術情報については、別途記事(zenn)で紹介予定です。
