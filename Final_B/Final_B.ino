#include <WiFiS3.h>
#include <DHT11.h>
#include "Arduino_LED_Matrix.h"
#include "arduino_secrets.h"

ArduinoLEDMatrix matrix;
WiFiClient client;

char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;

const char SERVER_IP[] = "192.168.4.2";
const int SERVER_PORT = 8000;
const char PATH[] = "/weather";

DHT11 dht11(2);

char postData[40];
char showMsg[80];

byte okIcon[8][12] = {
  {0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,0,0},
  {0,0,0,0,0,0,0,0,1,1,0,0},
  {0,0,0,0,0,0,0,1,1,0,0,0},
  {0,1,0,0,0,0,1,1,0,0,0,0},
  {0,1,1,0,0,1,1,0,0,0,0,0},
  {0,0,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,1,1,0,0,0,0,0,0,0}
};

byte warnIcon[8][12] = {
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0},
  {0,0,0,1,1,0,0,1,1,0,0,0},
  {0,0,1,1,0,0,0,0,1,1,0,0},
  {0,1,1,0,0,1,1,0,0,1,1,0},
  {1,1,0,0,0,1,1,0,0,0,1,1},
  {1,1,1,1,1,1,1,1,1,1,1,1},
  {0,0,0,0,0,1,1,0,0,0,0,0}
};

void setup() {
  Serial.begin(9600);
  matrix.begin();
  showIcon(warnIcon);

  Serial.println("Starting Arduino AP...");
  int status = WiFi.beginAP(ssid, pass);

  if (status != WL_AP_LISTENING) {
    Serial.println("AP failed");
    showIcon(warnIcon);
    while (true) delay(1000);
  }

  Serial.println("AP started");
  Serial.print("AP SSID: "); Serial.println(ssid);
  Serial.print("AP IP: "); Serial.println(WiFi.localIP());

  showIcon(okIcon);
  delay(1000);
}

void loop() {
  int temperature = 0;
  int humidity = 0;

  int result = dht11.readTemperatureHumidity(temperature, humidity);
  if (result != 0) {
    Serial.print("DHT11 error: ");
    Serial.println(DHT11::getErrorString(result));
    showIcon(warnIcon);
    delay(10000);
    return;
  }

  snprintf(postData, sizeof(postData), "%d,%d", temperature, humidity);
  Serial.print("Sensor data: ");
  Serial.println(postData);

  snprintf(showMsg, sizeof(showMsg), "Temp. %d C Humid. %d%%", temperature, humidity);
  scrollText(showMsg);

  int ok = sendToServer(postData);
  if (ok) {
    Serial.println("POST Success");
    showIcon(okIcon);
  } else {
    Serial.println("POST Failed");
    showIcon(warnIcon);
  }
  delay(0);
}

int sendToServer(const char *data) {
  if (!client.connect(SERVER_IP, SERVER_PORT)) return 0;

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

  unsigned long startTime = millis();
  while (client.connected() && !client.available()) {
    if (millis() - startTime > 5000) {
      client.stop();
      return 0;
    }
  }

  while (client.available()) {
    char c = client.read();
    Serial.write(c);
  }
  Serial.println();
  client.stop();
  return 1;
}

void showIcon(byte icon[8][12]) {
  matrix.renderBitmap(icon, 8, 12);
}

void scrollText(const char *text) {
  int textLen = strlen(text);
  int width = textLen * 6;
  byte frame[8][12];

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
}

void clearFrame(byte frame[8][12]) {
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 12; x++) frame[y][x] = 0;
  }
}

int getTextPixel(const char *text, int x, int y) {
  if (x < 0 || y < 0 || y > 6) return 0;

  int charIndex = x / 6;
  int col = x % 6;

  if (charIndex >= strlen(text) || col >= 5) return 0;

  return getCharColumn(text[charIndex], col) & (1 << y);
}

byte getCharColumn(char c, int col) {
  byte font[5] = {0, 0, 0, 0, 0};
  switch (c) {
    case '0': { byte f[5] = {62,81,73,69,62}; memcpy(font, f, 5); break; }
    case '1': { byte f[5] = {0,66,127,64,0}; memcpy(font, f, 5); break; }
    case '2': { byte f[5] = {98,81,73,73,70}; memcpy(font, f, 5); break; }
    case '3': { byte f[5] = {34,65,73,73,54}; memcpy(font, f, 5); break; }
    case '4': { byte f[5] = {24,20,18,127,16}; memcpy(font, f, 5); break; }
    case '5': { byte f[5] = {39,69,69,69,57}; memcpy(font, f, 5); break; }
    case '6': { byte f[5] = {60,74,73,73,48}; memcpy(font, f, 5); break; }
    case '7': { byte f[5] = {1,113,9,5,3}; memcpy(font, f, 5); break; }
    case '8': { byte f[5] = {54,73,73,73,54}; memcpy(font, f, 5); break; }
    case '9': { byte f[5] = {6,73,73,41,30}; memcpy(font, f, 5); break; }
    case 'C': { byte f[5] = {62,65,65,65,34}; memcpy(font, f, 5); break; }
    case 'H': { byte f[5] = {127,8,8,8,127}; memcpy(font, f, 5); break; }
    case 'T': { byte f[5] = {1,1,127,1,1}; memcpy(font, f, 5); break; }
    case 'd': { byte f[5] = {56,68,68,36,127}; memcpy(font, f, 5); break; }
    case 'e': { byte f[5] = {56,84,84,84,24}; memcpy(font, f, 5); break; }
    case 'i': { byte f[5] = {0,68,125,64,0}; memcpy(font, f, 5); break; }
    case 'm': { byte f[5] = {124,4,120,4,120}; memcpy(font, f, 5); break; }
    case 'p': { byte f[5] = {124,20,20,20,8}; memcpy(font, f, 5); break; }
    case 'u': { byte f[5] = {60,64,64,32,124}; memcpy(font, f, 5); break; }
    case '.': { byte f[5] = {0,96,96,0,0}; memcpy(font, f, 5); break; }
    case '%': { byte f[5] = {35,19,8,100,98}; memcpy(font, f, 5); break; }
    case ' ': { byte f[5] = {0,0,0,0,0}; memcpy(font, f, 5); break; }
  }
  return font[col];
}