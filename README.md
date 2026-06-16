# Final B - Arduino AP Weather Logger with C Server

## 一、作品簡介

本專案是 Final 作業第 B 題的實作，主要目標是讓 Arduino 建立自己的 WiFi AP，讓電腦可以連線到 Arduino 建立的無線網路。接著，Arduino 透過 DHT11 感測器讀取目前環境的溫度與濕度，並使用 HTTP POST 將資料送到電腦端執行的 C 語言 Server。Server 收到資料後，會將時間、溫度與濕度儲存到 CSV 檔案中，同時也提供一個簡單的網頁，可以用瀏覽器查看最新一筆資料。

這份作業的重點不只是讓 Arduino 讀取感測器數值，而是建立一個完整的小型資料傳輸系統。整體架構包含 Arduino AP、DHT11 感測器、HTTP POST、Windows C Server、CSV 資料儲存，以及 Arduino LED Matrix 顯示。換句話說，Arduino 在這個系統中同時扮演「無線基地台」與「資料傳送端」的角色，而電腦則扮演「資料接收端」與「資料儲存端」。

我在基本功能之外，也額外加入 LED Matrix 即時顯示、成功與錯誤圖示、HTTP request 解析、CSV 初始化、重複資料避免寫入，以及瀏覽器查看最新資料等功能，讓整體作品比較像一個完整的溫濕度資料紀錄系統。

---

## 二、系統架構

本專案由兩個主要程式組成：

1. Arduino 程式：`Final_B.ino`
2. 電腦端 C Server：`final_B.c`

整體資料流程如下：

```text
DHT11 感測器
    ↓
Arduino 讀取溫度與濕度
    ↓
Arduino 建立 WiFi AP
    ↓
電腦連線到 Arduino 建立的 WiFi AP
    ↓
Arduino 使用 HTTP POST 傳送資料到電腦 Server
    ↓
C Server 接收 POST 資料
    ↓
Server 將資料寫入 weather_data.csv
    ↓
瀏覽器可查看最新一筆溫濕度資料
```

本作業的設計重點是讓 Arduino 和電腦在同一個由 Arduino 建立的區域網路中互相通訊。Arduino 建立 AP 後，電腦連上這個 AP，並在電腦端啟動 Server。Arduino 會把 DHT11 讀到的資料送到電腦的 IP 位址 `192.168.4.2`，Server 則在 port `8000` 等待資料。

---

## 三、檔案結構

本專案主要包含 Arduino 端程式與電腦端 C Server 程式。實際檔案結構如下：

```text
Final_B/
├── Final_B.ino
└── arduino_secrets.h
final_B.c
```

其中 `Final_B/` 資料夾內放的是 Arduino 相關程式，而 `final_B.c` 則是電腦端執行的 C 語言 Server 程式。

### `Final_B/Final_B.ino`

這是 Arduino 端的主要程式，負責：

* 建立 Arduino WiFi AP。
* 讀取 DHT11 溫度與濕度。
* 將感測器資料組成 `temperature,humidity` 格式。
* 使用 HTTP POST 將資料送到電腦端 Server。
* 在 LED Matrix 上顯示溫度與濕度。
* 使用圖示顯示目前傳送成功或失敗。

### `Final_B/arduino_secrets.h`

這個檔案用來存放 Arduino AP 的 SSID 與密碼：

```cpp
#define SECRET_SSID "MSI 8955"
#define SECRET_PASS "你的 WiFi 密碼"
```

這裡的 SSID 和 password 是 Arduino 建立 AP 時使用的網路名稱與密碼。電腦需要連上這個 AP，才能和 Arduino 在同一個區域網路中通訊。

> 注意：如果要把專案放到 GitHub，建議不要上傳真正的 `arduino_secrets.h`，避免 WiFi 密碼外洩。可以改成提供一個 `arduino_secrets_example.h` 作為範例。

### `final_B.c`

這是電腦端的 C 語言 HTTP Server，負責：

* 在 Windows 上使用 Winsock 建立 TCP Server。
* 監聽 port `8000`。
* 接收 Arduino 傳來的 HTTP POST。
* 解析 POST body 中的溫度與濕度。
* 將資料寫入 CSV 檔案。
* 提供首頁 `/`，讓使用者可以用瀏覽器查看最新一筆資料。

---

## 四、自我檢核表

以下整理本作業的指定功能與 Bonus 功能完成情況。

| 檢核項目                                                         | 是否完成 | 說明                                                                               |
| ------------------------------------------------------------ | ---: | -------------------------------------------------------------------------------- |
| Your computer can connect to the WiFi AP Created by Arduino. | ✅ 完成 | Arduino 使用 `WiFi.beginAP(ssid, pass)` 建立 AP，電腦可以連線到 Arduino 建立的 WiFi 網路。         |
| Your Arduino can send out HTTP POST to the server.           | ✅ 完成 | Arduino 使用 `WiFiClient` 連線到電腦端 Server，並對 `/weather` 送出 HTTP POST。                |
| Your Server can save and accept the data accordingly.        | ✅ 完成 | C Server 可以接收 Arduino 傳來的資料，解析溫度與濕度，並寫入 `weather_data.csv`。                      |
| Bonus: Your own creativity.                                  | ✅ 完成 | 額外完成 LED Matrix 捲動顯示、成功圖示、警告圖示、CSV 初始化、避免重複資料寫入、HTTP request 完整接收，以及網頁查看最新資料等功能。 |

---

## 五、Arduino 端功能說明

Arduino 端程式主要完成四件事情：

1. 建立 WiFi AP。
2. 讀取 DHT11 溫濕度資料。
3. 將資料 POST 到電腦 Server。
4. 在 LED Matrix 上顯示狀態與感測器資料。

---

## 六、Arduino 建立 WiFi AP

在 `setup()` 中，Arduino 會先啟動 Serial Monitor 與 LED Matrix：

```cpp
Serial.begin(9600);
matrix.begin();
showIcon(warnIcon);
```

接著使用以下程式建立 WiFi AP：

```cpp
int status = WiFi.beginAP(ssid, pass);
```

其中 `ssid` 與 `pass` 來自 `arduino_secrets.h`：

```cpp
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
```

如果 AP 建立失敗，程式會印出錯誤訊息，並在 LED Matrix 上顯示警告圖示：

```cpp
if (status != WL_AP_LISTENING) {
  Serial.println("AP failed");
  showIcon(warnIcon);
  while (true) delay(1000);
}
```

如果 AP 建立成功，Serial Monitor 會顯示：

```text
AP started
AP SSID: MSI 8955
AP IP: 192.168.4.1
```

這代表 Arduino 已成功建立 WiFi AP。此時電腦需要連上 Arduino 建立的 WiFi 網路，才能接收 Arduino 後續送出的資料。

---

## 七、電腦連線到 Arduino AP

Arduino 建立 AP 後，電腦需要手動連線到 Arduino 的 WiFi。

操作流程如下：

1. 打開電腦的 WiFi 清單。
2. 找到 Arduino 建立的 WiFi 名稱，例如：

```text
MSI 8955
```

3. 輸入 `arduino_secrets.h` 中設定的密碼。
4. 連線成功後，電腦會和 Arduino 在同一個區域網路中。

在本程式的設定中，Arduino 端會使用：

```cpp
const char SERVER_IP[] = "192.168.4.2";
const int SERVER_PORT = 8000;
```

也就是說，Arduino 會嘗試把資料送到：

```text
http://192.168.4.2:8000/weather
```

因此電腦連上 Arduino AP 後，需要確認電腦在該網路中的 IP 是 `192.168.4.2`。如果電腦取得的 IP 不同，就需要修改 Arduino 程式中的 `SERVER_IP`。

---

## 八、DHT11 感測器讀取

本專案使用 DHT11 感測器讀取溫度與濕度，感測器接在 Arduino 的第 2 腳位：

```cpp
DHT11 dht11(2);
```

在 `loop()` 中，每一輪都會讀取一次溫濕度：

```cpp
int temperature = 0;
int humidity = 0;

int result = dht11.readTemperatureHumidity(temperature, humidity);
```

如果讀取失敗，程式會印出錯誤原因，並顯示警告圖示：

```cpp
if (result != 0) {
  Serial.print("DHT11 error: ");
  Serial.println(DHT11::getErrorString(result));
  showIcon(warnIcon);
  delay(10000);
  return;
}
```

這樣可以避免 DHT11 發生錯誤時，Arduino 仍然送出不正確的資料。

---

## 九、Arduino POST 資料格式

DHT11 讀取成功後，Arduino 會把溫度與濕度組成以下格式：

```text
temperature,humidity
```

例如：

```text
27,76
```

程式中使用 `snprintf()` 組出 POST body：

```cpp
snprintf(postData, sizeof(postData), "%d,%d", temperature, humidity);
```

接著會在 Serial Monitor 印出目前感測器資料：

```cpp
Serial.print("Sensor data: ");
Serial.println(postData);
```

這樣展示時可以很清楚看到 Arduino 實際送出的資料內容。

---

## 十、Arduino HTTP POST 傳送功能

Arduino 端的 HTTP POST 是由 `sendToServer()` 函式完成。

首先，Arduino 會連線到電腦端 Server：

```cpp
if (!client.connect(SERVER_IP, SERVER_PORT)) return 0;
```

如果連線失敗，函式會回傳 `0`，主程式會顯示警告圖示。

連線成功後，Arduino 會送出 HTTP POST request：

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
client.flush();
```

本專案的 POST 路徑是：

```cpp
const char PATH[] = "/weather";
```

Content-Type 設定為：

```text
text/plain
```

因此 Arduino 實際送出的 body 就會是單純文字格式，例如：

```text
27,76
```

這讓 Server 端解析起來比較簡單，也符合本作業主要需求。

---

## 十一、Arduino 接收 Server 回應

Arduino 送出 POST 後，會等待 Server 回應：

```cpp
unsigned long startTime = millis();

while (client.connected() && !client.available()) {
  if (millis() - startTime > 5000) {
    client.stop();
    return 0;
  }
}
```

如果超過 5 秒沒有收到回應，就會停止連線並判定失敗。這樣可以避免 Server 沒有回應時，Arduino 一直卡在等待狀態。

如果 Server 有回應，Arduino 會把回應內容印在 Serial Monitor：

```cpp
while (client.available()) {
  char c = client.read();
  Serial.write(c);
}
```

最後關閉連線：

```cpp
client.stop();
return 1;
```

如果 POST 成功，主程式會顯示成功圖示；如果 POST 失敗，則顯示警告圖示。

---

## 十二、Arduino LED Matrix 顯示功能

Arduino 每次讀取到溫濕度後，會先將資料組成適合顯示的文字：

```cpp
snprintf(showMsg, sizeof(showMsg), "Temp. %d C Humid. %d%%", temperature, humidity);
```

顯示文字大致如下：

```text
Temp. 27 C Humid. 76%
```

因為 LED Matrix 的顯示範圍只有 8x12，無法一次顯示完整句子，所以我使用捲動文字的方式顯示。

主要呼叫：

```cpp
scrollText(showMsg);
```

`scrollText()` 會根據文字長度計算捲動範圍：

```cpp
int textLen = strlen(text);
int width = textLen * 6;
```

每個字元使用 5 欄顯示，再加上 1 欄空白作為間距，所以每個字元約佔 6 欄。

透過以下迴圈，文字會在 LED Matrix 上由右往左捲動：

```cpp
for (int shift = -12; shift < width; shift++) {
  clearFrame(frame);

  for (int y = 0; y < 7; y++) {
    for (int x = 0; x < 12; x++) {
      int realX = x + shift;
      if (getTextPixel(text, realX, y)) frame[y][x] = 1;
    }
  }

  matrix.renderBitmap(frame, 8, 12);
  delay(70);
}
```

這讓 Arduino 不只把資料送到 Server，也可以在本機端直接顯示目前的溫度與濕度。

---

## 十三、LED Matrix 圖示設計

本專案設計了兩個狀態圖示：

1. 成功圖示 `okIcon`
2. 警告圖示 `warnIcon`

### 成功圖示

當 Arduino AP 成功建立，或 POST 成功傳送資料後，LED Matrix 會顯示勾勾圖示：

```cpp
showIcon(okIcon);
```

這代表目前系統狀態正常。

### 警告圖示

當發生以下情況時，LED Matrix 會顯示警告圖示：

* AP 建立失敗。
* DHT11 讀取失敗。
* 無法連線到 Server。
* Server 超過 5 秒沒有回應。
* POST 傳送失敗。

警告圖示可以讓使用者即使不看 Serial Monitor，也能知道目前系統出現問題。

---

## 十四、自製 LED Matrix 字型

為了讓 LED Matrix 能顯示文字，我在程式中定義了簡單的 5x7 字型。

主要函式是：

```cpp
byte getCharColumn(char c, int col)
```

每個字元由 5 個 byte 組成，每個 byte 代表該字元的一欄像素。例如數字 `0`：

```cpp
case '0': {
  byte f[5] = {62,81,73,69,62};
  memcpy(font, f, 5);
  break;
}
```

目前支援的字元包含：

* 數字：`0` 到 `9`
* 大寫字母：`C`, `H`, `T`
* 小寫字母：`d`, `e`, `i`, `m`, `p`, `u`
* 符號：`.`, `%`, 空白

這些字元足夠顯示：

```text
Temp. 27 C Humid. 76%
```

---

## 十五、C Server 功能說明

電腦端的 `final_B.c` 是一個用 C 語言寫的簡易 HTTP Server，執行於 Windows 環境，使用 Winsock2 進行 socket 通訊。

程式開頭包含：

```c
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
```

Server 監聽的 port 設定為：

```c
#define PORT 8000
```

CSV 輸出路徑設定為：

```c
#define CSV_FILE "F:\\M12\\N\\weather_data.csv"
```

因此收到資料後，Server 會將資料儲存到：

```text
F:\M12\N\weather_data.csv
```

---

## 十六、CSV 初始化功能

Server 啟動後，會先呼叫：

```c
init_csv();
```

這個函式會檢查 CSV 檔案是否存在。如果不存在，就會自動建立檔案並寫入表頭：

```c
fprintf(fp, "received_datetime,temperature,humidity\n");
```

因此 CSV 檔案一開始會長這樣：

```csv
received_datetime,temperature,humidity
```

這個設計可以避免第一次執行程式時，因為沒有 CSV 檔案而造成寫入失敗。

---

## 十七、C Server 啟動與監聽

Server 使用 Winsock 初始化網路功能：

```c
WSAStartup(MAKEWORD(2, 2), &wsa);
```

接著建立 socket：

```c
server_socket = socket(AF_INET, SOCK_STREAM, 0);
```

並綁定到 port `8000`：

```c
server_addr.sin_family = AF_INET;
server_addr.sin_addr.s_addr = INADDR_ANY;
server_addr.sin_port = htons(PORT);
```

其中 `INADDR_ANY` 代表 Server 可以接受本機所有網路介面收到的連線。這對本作業很重要，因為電腦是透過 Arduino AP 的網路介面接收 Arduino 傳來的資料。

Server 啟動成功後，會顯示：

```text
Weather Server is running on port 8000...
Open browser: http://localhost:8000/
```

接著 Server 會進入無限迴圈，持續等待 client 連線：

```c
while (1) {
    client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
    ...
}
```

---

## 十八、HTTP Request 接收設計

Server 端使用 `receive_request()` 函式接收完整 HTTP request。

這個函式不只是簡單呼叫一次 `recv()`，而是會持續接收資料，直到收到完整 header 與 body。

它會尋找 HTTP header 結束位置：

```c
header_end = strstr(buffer, "\r\n\r\n");
```

也會讀取 `Content-Length`：

```c
char *cl = strstr(buffer, "Content-Length:");
if (cl != NULL) sscanf(cl, "Content-Length: %d", &content_length);
```

接著判斷 body 長度是否已經收完整：

```c
if (body_len >= content_length) return 1;
```

這個設計比單純接收一次資料更穩定，因為 TCP 資料不一定會一次完整送達。透過 `Content-Length` 判斷，可以確保 Server 有收到 Arduino 傳來的完整 POST body。

---

## 十九、Server 路由處理

Server 收到 request 後，會根據 HTTP method 與 path 決定要做什麼。

```c
if (strncmp(buffer, "GET / ", 6) == 0 || strncmp(buffer, "GET /HTTP", 9) == 0) {
    handle_get_home(client_socket);
} else if (strncmp(buffer, "POST /weather", 13) == 0) {
    handle_post_weather(client_socket, buffer);
} else {
    send_response(client_socket, "404 Not Found", "text/plain", "Not Found");
}
```

目前支援兩個主要路由：

| 路由              | 功能                  |
| --------------- | ------------------- |
| `GET /`         | 顯示最新一筆溫濕度資料         |
| `POST /weather` | 接收 Arduino 傳來的溫濕度資料 |

如果收到其他路徑，Server 會回傳：

```text
404 Not Found
```

---

## 二十、Server 接收 Arduino POST 資料

Arduino 送出的資料格式為：

```text
temperature,humidity
```

例如：

```text
27,76
```

Server 在 `handle_post_weather()` 中會先找到 HTTP body：

```c
body = strstr(request, "\r\n\r\n");
body += 4;
```

接著將 body 複製到 `data`：

```c
strncpy(data, body, sizeof(data) - 1);
data[sizeof(data) - 1] = '\0';
trim(data);
```

如果資料格式不包含逗號，Server 會回傳錯誤：

```c
if (p == NULL) {
    send_response(client, "400 Bad Request", "text/plain", "Bad data format");
    return;
}
```

如果格式正確，Server 會用逗號切出溫度與濕度：

```c
*p = '\0';

strcpy(temp, data);
strcpy(humid, p + 1);
trim(temp);
trim(humid);
```

---

## 二十一、避免重複資料寫入

本專案額外加入了避免重複資料寫入 CSV 的功能。

Server 在寫入新資料前，會先讀取 CSV 中最新一筆紀錄：

```c
if (get_latest_record(latest_time, latest_temp, latest_humid)) {
    if (strcmp(latest_temp, temp) == 0 && strcmp(latest_humid, humid) == 0) {
        printf("Same data. Not saved.\n");
        send_response(client, "200 OK", "text/plain", "Same data. Not saved.");
        return;
    }
}
```

如果最新一筆資料的溫度與濕度都和目前收到的一樣，就不會重複寫入 CSV。

這樣做的好處是可以避免感測器數值短時間沒有變化時，CSV 中出現大量完全相同的資料，讓資料紀錄更乾淨。

---

## 二十二、CSV 資料儲存格式

如果收到的資料是新的，Server 會取得電腦目前時間：

```c
time_t now = time(NULL);
struct tm *local_time = localtime(&now);
char time_text[64];
strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S", local_time);
```

然後開啟 CSV 檔案並附加一筆新資料：

```c
fprintf(fp, "%s,%s,%s\n", time_text, temp, humid);
```

CSV 寫入格式如下：

```csv
received_datetime,temperature,humidity
2026-06-16 20:10:30,27,76
2026-06-16 20:10:45,28,75
```

欄位說明如下：

| 欄位                  | 說明                   |
| ------------------- | -------------------- |
| `received_datetime` | Server 收到資料的電腦本機時間   |
| `temperature`       | Arduino DHT11 讀取到的溫度 |
| `humidity`          | Arduino DHT11 讀取到的濕度 |

---

## 二十三、Server 首頁顯示最新資料

除了接收 Arduino 資料之外，Server 也提供簡單的首頁功能。

當使用者在瀏覽器打開：

```text
http://localhost:8000/
```

Server 會讀取 CSV 中最新一筆資料，並回傳 HTML 頁面。

如果已有資料，頁面會顯示：

```html
<h1>Weather Server</h1>
<p><b>Latest Time:</b> 2026-06-16 20:10:30</p>
<p><b>Latest Temperature:</b> 27 C</p>
<p><b>Latest Humidity:</b> 76 %</p>
```

如果還沒有收到任何資料，頁面會顯示：

```html
<h1>Weather Server</h1>
<p>No data received yet.</p>
```

這個功能讓使用者不用直接打開 CSV，也能快速確認目前 Server 是否有成功收到 Arduino 傳來的資料。

---

## 二十四、HTTP Response 設計

Server 使用 `send_response()` 統一產生 HTTP response。

```c
snprintf(response, sizeof(response),
         "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
         status, content_type, (int)strlen(body), body);
```

回應內容包含：

* HTTP status
* Content-Type
* Content-Length
* Connection: close
* Body

例如資料成功儲存時，Server 會回傳：

```text
HTTP/1.1 200 OK
Content-Type: text/plain
Content-Length: 5
Connection: close

Saved
```

如果資料和上一筆相同，Server 會回傳：

```text
Same data. Not saved.
```

這些回應也會被 Arduino 印在 Serial Monitor 中，方便確認 POST 是否成功。

---

## 二十五、如何執行本專案

### Step 1：建立 `arduino_secrets.h`

在 `Final_B.ino` 同一個資料夾中建立 `arduino_secrets.h`：

```cpp
#define SECRET_SSID "MSI 8955"
#define SECRET_PASS "你的 WiFi 密碼"
```

這裡設定的是 Arduino 要建立的 AP 名稱與密碼。

---

### Step 2：上傳 Arduino 程式

使用 Arduino IDE 開啟：

```text
Final_B.ino
```

確認開發板選擇正確，例如：

```text
Arduino UNO R4 WiFi
```

接著上傳程式。

---

### Step 3：開啟 Serial Monitor

Serial Monitor 設定為：

```text
9600 baud
```

如果 Arduino AP 成功建立，會看到類似：

```text
Starting Arduino AP...
AP started
AP SSID: MSI 8955
AP IP: 192.168.4.1
```

---

### Step 4：讓電腦連線到 Arduino AP

在電腦 WiFi 清單中選擇 Arduino 建立的 AP，例如：

```text
MSI 8955
```

輸入 `arduino_secrets.h` 中設定的密碼後連線。

連線完成後，建議確認電腦在此網路中的 IP 是否為：

```text
192.168.4.2
```

因為 Arduino 程式目前設定要把資料送到：

```cpp
const char SERVER_IP[] = "192.168.4.2";
```

如果電腦的 IP 不同，需要修改 `SERVER_IP` 後重新上傳 Arduino 程式。

---

### Step 5：編譯並執行 C Server

本 Server 使用 Windows Winsock2，因此需要在 Windows 環境編譯。

如果使用 MinGW，可以使用：

```bash
gcc final_B.c -o final_B.exe -lws2_32
```

接著執行：

```bash
final_B.exe
```

成功後會看到：

```text
Weather Server is running on port 8000...
Open browser: http://localhost:8000/
```

---

### Step 6：確認 Arduino 是否成功 POST

當 Arduino 讀取到 DHT11 資料後，Serial Monitor 會顯示類似：

```text
Sensor data: 27,76
```

如果 Server 成功收到並儲存，Arduino 端會看到：

```text
POST Success
```

Server 端則會顯示：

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

如果資料和上一筆相同，Server 會顯示：

```text
Same data. Not saved.
```

這是正常情況，代表重複資料沒有被寫入 CSV。

---

### Step 7：用瀏覽器查看最新資料

打開瀏覽器並輸入：

```text
http://localhost:8000/
```

如果 Server 已經收到資料，會看到最新一筆溫濕度紀錄。

---

## 二十六、展示時可以觀察的結果

展示時可以依序觀察以下現象：

1. Arduino 啟動後，LED Matrix 先顯示警告圖示，代表系統正在初始化。
2. Arduino 成功建立 WiFi AP 後，LED Matrix 顯示成功圖示。
3. 電腦可以連上 Arduino 建立的 WiFi AP。
4. 電腦端 C Server 成功監聽 port `8000`。
5. Arduino 讀取 DHT11 溫度與濕度。
6. Arduino LED Matrix 捲動顯示目前溫濕度。
7. Arduino 對 Server 送出 HTTP POST。
8. Server 接收資料並印出 request 內容。
9. Server 將資料寫入 `weather_data.csv`。
10. 瀏覽器首頁可以顯示最新一筆資料。
11. 若 POST 成功，Arduino 顯示成功圖示。
12. 若 POST 失敗或感測器錯誤，Arduino 顯示警告圖示。

---

## 二十七、Bonus 功能整理

除了老師指定的功能之外，本專案額外完成以下功能：

| Bonus 功能                | 說明                                                      |
| ----------------------- | ------------------------------------------------------- |
| Arduino LED Matrix 捲動文字 | Arduino 會即時顯示目前 DHT11 讀到的溫度與濕度。                         |
| 成功圖示                    | AP 建立成功或 POST 成功時，LED Matrix 會顯示勾勾圖示。                   |
| 警告圖示                    | AP 失敗、DHT11 錯誤、POST 失敗或 Server 無回應時，LED Matrix 會顯示警告圖示。 |
| 自製 5x7 字型               | 自行定義 LED Matrix 字型，支援顯示溫度與濕度文字。                         |
| Server 自動建立 CSV         | 如果 `weather_data.csv` 不存在，Server 會自動建立並加入表頭。            |
| Server 儲存接收時間           | CSV 不只記錄溫度與濕度，也會記錄 Server 收到資料的時間。                      |
| 避免重複資料寫入                | 如果目前收到的溫濕度和上一筆相同，Server 不會重複寫入 CSV。                     |
| HTTP request 完整接收       | Server 會根據 `Content-Length` 判斷 POST body 是否接收完成。        |
| 首頁查看最新資料                | 使用者可以用瀏覽器開啟 `http://localhost:8000/` 查看最新紀錄。            |
| Serial Monitor 除錯資訊     | Arduino 會印出感測器資料、POST 結果與 Server 回應，方便展示與除錯。            |

---

## 二十八、注意事項

### 1. 不要把真正的 WiFi 密碼上傳到 GitHub

建議在 `.gitignore` 中加入：

```gitignore
arduino_secrets.h
```

並另外提供一個範例檔案：

```cpp
#define SECRET_SSID "your_ap_name"
#define SECRET_PASS "your_ap_password"
```

### 2. 電腦必須連上 Arduino 建立的 AP

因為這題要求電腦連線到 Arduino 建立的 WiFi AP，所以電腦必須先連到 Arduino AP，Server 才能接收 Arduino 傳來的資料。

### 3. Server IP 要和電腦實際 IP 一致

Arduino 目前設定：

```cpp
const char SERVER_IP[] = "192.168.4.2";
```

如果電腦連上 Arduino AP 後不是這個 IP，需要修改程式中的 `SERVER_IP`。

### 4. C Server 需要先啟動

如果 Arduino 已經開始送資料，但電腦端 Server 還沒啟動，Arduino 會顯示 POST 失敗。只要啟動 Server 後，下一次傳送就可以成功。

### 5. CSV 路徑需要存在

目前 CSV 設定為：

```c
#define CSV_FILE "F:\\M12\\N\\weather_data.csv"
```

因此電腦上需要存在 `F:\M12\N\` 這個資料夾。如果資料夾不存在，Server 可能無法建立 CSV。若要放到其他電腦執行，可以修改這個路徑。


---
