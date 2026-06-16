# Final B - Arduino AP Weather Logger

## 一、作品簡介

本專案是 Final 作業第 B 題的實作，主要目標是讓 Arduino 建立一個 WiFi AP，讓電腦可以連線到 Arduino 建立的無線網路。接著，Arduino 會透過 DHT11 感測器讀取目前環境的溫度與濕度，並使用 HTTP POST 將資料送到電腦端執行的 C 語言 Server。Server 收到資料後，會把接收時間、溫度與濕度存進 CSV 檔案，同時也提供一個簡單的網頁，方便查看最新一筆資料。

這份程式想完成的是一個小型的溫濕度資料紀錄系統。Arduino 在這裡負責建立 AP、讀取感測器、顯示資料並傳送資料；電腦則負責連上 Arduino 建立的 AP，並執行 Server 來接收與保存資料。

---

## 二、系統架構

本專案包含 Arduino 端與電腦端兩個部分。

```text
DHT11 感測器
    ↓
Arduino 讀取溫度與濕度
    ↓
Arduino 建立 WiFi AP：ArduinoWeather
    ↓
電腦連線到 ArduinoWeather
    ↓
電腦端執行 C Server
    ↓
Arduino 使用 HTTP POST 傳送資料到 192.168.4.2:8000/weather
    ↓
Server 接收資料並寫入 weather_data.csv
    ↓
瀏覽器可查看最新一筆資料
```

需要特別說明的是，本題的 AP 是由 Arduino 建立的，不是 Arduino 去連一般家用 WiFi。電腦必須先連上 Arduino 建立的 `ArduinoWeather`，電腦端的 Server 才能接收 Arduino 傳來的資料。

---

## 三、檔案結構

本專案的實際檔案結構如下：

```text
Final_B/
├── Final_B.ino
└── arduino_secrets.h
final_B.c
```

其中：

* `Final_B/Final_B.ino`：Arduino 端主程式。
* `Final_B/arduino_secrets.h`：Arduino AP 的 SSID 與密碼設定。
* `final_B.c`：電腦端執行的 C 語言 Server。

---

## 四、自我檢核表

| 檢核項目                                                         | 是否完成 | 說明                                                                    |
| ------------------------------------------------------------ | ---: | --------------------------------------------------------------------- |
| Your computer can connect to the WiFi AP Created by Arduino. | ✅ 完成 | Arduino 使用 `WiFi.beginAP(ssid, pass)` 建立 AP，電腦可以連線到 `ArduinoWeather`。 |
| Your Arduino can send out HTTP POST to the server.           | ✅ 完成 | Arduino 使用 `WiFiClient` 對電腦端 Server 的 `/weather` 路徑送出 HTTP POST。      |
| Your Server can save and accept the data accordingly.        | ✅ 完成 | C Server 可以接收 Arduino 傳來的溫濕度資料，並寫入 `weather_data.csv`。                |
| Bonus: Your own creativity.                                  | ✅ 完成 | 額外加入 LED Matrix 捲動顯示、成功圖示、警告圖示、CSV 初始化、避免重複資料寫入，以及首頁顯示最新資料。           |

---

## 五、Arduino 端功能

Arduino 端程式為 `Final_B/Final_B.ino`，主要負責建立 AP、讀取 DHT11、顯示資料，以及將資料傳送到 Server。

### 1. 建立 Arduino WiFi AP

Arduino 會使用 `arduino_secrets.h` 裡的設定建立 AP：

```cpp
#define SECRET_SSID "ArduinoWeather"
#define SECRET_PASS "12345678"
```

在程式中會透過以下指令啟動 AP：

```cpp
int status = WiFi.beginAP(ssid, pass);
```

AP 建立成功後，Serial Monitor 會顯示類似：

```text
AP started
AP SSID: ArduinoWeather
AP IP: 192.168.4.1
```

此時電腦需要連線到 `ArduinoWeather`，才能和 Arduino 在同一個區域網路中通訊。

---

### 2. 讀取 DHT11 溫濕度

本專案使用 DHT11 感測器讀取溫度與濕度，感測器接在 Arduino 的第 2 腳位：

```cpp
DHT11 dht11(2);
```

每一輪 loop 中，Arduino 會讀取一次溫濕度：

```cpp
int result = dht11.readTemperatureHumidity(temperature, humidity);
```

如果讀取失敗，程式會在 Serial Monitor 印出錯誤訊息，並在 LED Matrix 顯示警告圖示。

---

### 3. 組成 POST 資料

DHT11 讀取成功後，Arduino 會把資料整理成以下格式：

```text
temperature,humidity
```

例如：

```text
27,76
```

程式中使用：

```cpp
snprintf(postData, sizeof(postData), "%d,%d", temperature, humidity);
```

這筆資料會被放進 HTTP POST 的 body 中送到電腦端 Server。

---

### 4. 使用 HTTP POST 傳送資料

Arduino 會將資料送到：

```text
http://192.168.4.2:8000/weather
```

程式中的 Server 設定如下：

```cpp
const char SERVER_IP[] = "192.168.4.2";
const int SERVER_PORT = 8000;
const char PATH[] = "/weather";
```

HTTP POST request 主要內容如下：

```cpp
client.print("POST ");
client.print(PATH);
client.println(" HTTP/1.1");
client.print("Host: ");
client.println(SERVER_IP);
client.println("Content-Type: text/plain");
client.print("Content-Length: ");
client.println(strlen(data));
client.println("Connection: close");
client.println();
client.print(data);
```

如果 POST 成功，Arduino 會顯示成功圖示；如果連線失敗或 Server 沒有回應，則會顯示警告圖示。

---

### 5. LED Matrix 顯示

Arduino 會把目前溫濕度顯示在 LED Matrix 上：

```text
Temp. 27 C Humid. 76%
```

因為 LED Matrix 的畫面較小，所以程式使用捲動文字的方式顯示。除了文字之外，也另外設計了兩個狀態圖示：

| 圖示         | 使用情況                                 |
| ---------- | ------------------------------------ |
| `okIcon`   | AP 建立成功或 POST 成功                     |
| `warnIcon` | AP 失敗、DHT11 讀取失敗、POST 失敗或 Server 無回應 |

---

## 六、電腦端 C Server 功能

電腦端程式為 `final_B.c`，使用 Windows Winsock2 撰寫，主要負責接收 Arduino 傳來的 HTTP POST，並將資料儲存成 CSV。

Server 監聽的 port 是：

```c
#define PORT 8000
```

CSV 檔案路徑設定為：

```c
#define CSV_FILE "F:\\M12\\N\\weather_data.csv"
```

也就是說，Server 收到資料後會寫入：

```text
F:\M12\N\weather_data.csv
```

---

### 1. 接收 POST 資料

Arduino 傳來的資料格式是：

```text
27,76
```

Server 會從 HTTP request 中取出 body，並用逗號分成溫度與濕度：

```c
char *p = strchr(data, ',');
*p = '\0';

strcpy(temp, data);
strcpy(humid, p + 1);
```

如果資料格式錯誤，Server 會回傳 `400 Bad Request`。

---

### 2. 儲存成 CSV

Server 會在啟動時檢查 CSV 是否存在。如果檔案不存在，會自動建立並加入表頭：

```csv
received_datetime,temperature,humidity
```

每次收到新的溫濕度資料時，Server 會加上當下電腦時間並寫入 CSV：

```csv
received_datetime,temperature,humidity
2026-06-16 20:10:30,27,76
```

欄位說明如下：

| 欄位                  | 說明             |
| ------------------- | -------------- |
| `received_datetime` | Server 收到資料的時間 |
| `temperature`       | Arduino 讀到的溫度  |
| `humidity`          | Arduino 讀到的濕度  |

---

### 3. 避免重複資料寫入

如果 Arduino 連續送來相同的溫度與濕度，Server 不會重複寫入 CSV，而是回傳：

```text
Same data. Not saved.
```

這樣可以避免 CSV 裡出現太多完全相同的資料，讓紀錄比較乾淨。

---

### 4. 提供簡單網頁

Server 也提供首頁：

```text
http://localhost:8000/
```

如果已經收到資料，頁面會顯示最新一筆紀錄，例如：

```html
<h1>Weather Server</h1>
<p><b>Latest Time:</b> 2026-06-16 20:10:30</p>
<p><b>Latest Temperature:</b> 27 C</p>
<p><b>Latest Humidity:</b> 76 %</p>
```

如果還沒有收到任何資料，則會顯示：

```text
No data received yet.
```

---

## 七、執行方式

### Step 1：建立 `arduino_secrets.h`

在 `Final_B/` 資料夾中建立 `arduino_secrets.h`：

```cpp
#define SECRET_SSID "ArduinoWeather"
#define SECRET_PASS "12345678"
```

這代表 Arduino 會建立一個名稱為 `ArduinoWeather` 的 WiFi AP。

---

### Step 2：上傳 Arduino 程式

使用 Arduino IDE 開啟：

```text
Final_B/Final_B.ino
```

選擇對應的開發板，例如：

```text
Arduino UNO R4 WiFi
```

接著上傳程式，並開啟 Serial Monitor，baud rate 設為：

```text
9600
```

---

### Step 3：電腦連線到 Arduino AP

在電腦 WiFi 清單中找到並連線：

```text
ArduinoWeather
```

密碼為：

```text
12345678
```

連線後，請確認電腦在這個網路中的 IP 是否為：

```text
192.168.4.2
```

因為 Arduino 程式目前會把資料送到 `192.168.4.2`。如果電腦取得的 IP 不同，需要修改 `Final_B.ino` 中的 `SERVER_IP`。

---

### Step 4：編譯並執行 C Server

請在 `final_B.c` 所在的資料夾開啟終端機。如果使用 MinGW，可以輸入：

```bash
gcc final_B.c -o final_B.exe -lws2_32
```

接著執行：

```bash
final_B.exe
```

執行成功後會看到：

```text
Weather Server is running on port 8000...
Open browser: http://localhost:8000/
```

---

### Step 5：確認資料是否成功傳送

Arduino 端如果讀取到資料，Serial Monitor 會顯示：

```text
Sensor data: 27,76
```

如果 Server 成功接收並儲存，Arduino 端會顯示：

```text
POST Success
```

Server 端會顯示類似：

```text
===== New Request =====
POST /weather HTTP/1.1
Host: 192.168.4.2
Content-Type: text/plain
Content-Length: 5
Connection: close

27,76

Received: 27,76
Saved: 2026-06-16 20:10:30, 27, 76
```

---

### Step 6：用瀏覽器查看最新資料

打開瀏覽器並輸入：

```text
http://localhost:8000/
```

如果 Server 已經收到資料，就會看到最新一筆溫濕度紀錄。

---

## 八、Bonus 功能整理

| Bonus 功能          | 說明                                     |
| ----------------- | -------------------------------------- |
| LED Matrix 捲動文字   | Arduino 會在 LED Matrix 上顯示目前溫度與濕度。      |
| 成功圖示              | AP 建立成功或 POST 成功時顯示勾勾圖示。               |
| 警告圖示              | AP 失敗、DHT11 錯誤或 POST 失敗時顯示警告圖示。        |
| 自製 5x7 字型         | 讓 LED Matrix 可以顯示英文字母、數字與符號。           |
| CSV 自動初始化         | Server 第一次執行時會自動建立 CSV 表頭。             |
| 避免重複寫入            | 若新資料和上一筆溫濕度相同，就不重複存檔。                  |
| 最新資料網頁            | 可透過 `http://localhost:8000/` 查看最新一筆資料。 |
| Serial Monitor 除錯 | 顯示感測器資料、POST 結果與 Server 回應，方便展示。       |

---

## 九、注意事項

1. 電腦一定要先連上 Arduino 建立的 `ArduinoWeather`，Server 才能接收 Arduino 傳來的資料。

2. Arduino 程式中的 Server IP 是：

```cpp
const char SERVER_IP[] = "192.168.4.2";
```

如果電腦連上 AP 後取得的 IP 不是 `192.168.4.2`，需要修改這個值。

3. 電腦端 C Server 要先啟動，Arduino 才能成功 POST 資料。

4. CSV 路徑目前設定為：

```c
#define CSV_FILE "F:\\M12\\N\\weather_data.csv"
```

如果在其他電腦執行，需要確認這個資料夾存在，或自行修改成適合的路徑。

5. 若要將專案放到 GitHub，建議確認 `arduino_secrets.h` 裡沒有放真正重要的個人密碼。本專案中的 `ArduinoWeather / 12345678` 是 Arduino 建立 AP 使用的名稱與密碼。
