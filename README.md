# M5Paper 月間カレンダー

<img width="664" height="1178" alt="image" src="https://github.com/user-attachments/assets/395a8815-17ba-4ba1-b5e9-04df65a51953" />

初代 M5Paper（ESP32 / 540×960 電子ペーパー）向けの単純な時計・月間カレンダーです。日曜始まりで、今日の日付を黒丸で表示します。時計は分が変わったときだけ、日付とカレンダーは日付が変わったときだけ更新します。

## 準備と書き込み

1. VS Code に PlatformIO IDE 拡張機能をインストールし、このフォルダーを開きます。
2. `include/config.example.h` を `include/m5paper_calendar_config.h` にコピーし、Wi-Fi の SSID とパスワードを設定します。2.4 GHz の Wi-Fi を使用してください。設定ファイルは Git の追跡対象外です。
3. M5Paper を USB 接続して PlatformIO の Upload を実行します。

初期設定は日本標準時（JST）と NICT の NTP サーバーです。別のタイムゾーンを使う場合は `TIME_ZONE` を POSIX TZ 形式で変更してください。画面の英語表記は内蔵フォントを使うためです。

## 動作

- 起動時に Wi-Fi と NTP で時刻を取得し、本体 RTC に保存します。同期後は Wi-Fi を切断します。
- 起動時に同期できなくても、有効な RTC があればその時刻で動作します。RTC が未設定または電圧低下で無効になった場合は `TIME NOT SET` と表示し、5 分ごとに同期を再試行します。Wi-Fi 設定の変更後は再書き込みしてください。
- RTC の精度によるずれを補正するには再起動してください。RTC の保持には本体への電源供給が必要です。
- 動作中はスリープしません。長時間の運用には USB 電源を推奨します。電子ペーパーの特性上、部分更新時にちらつきや残像が生じることがあります。

## カレンダー計算のテスト

ホストに C++ コンパイラーがある場合、次のコマンドで実行できます。

```sh
g++ -std=c++11 -I include test/calendar_test.cpp -o calendar_test
./calendar_test
```