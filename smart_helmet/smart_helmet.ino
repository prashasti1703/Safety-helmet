#include <Wire.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>

// ---- WiFi Details ----
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ---- Base44 Endpoint ----
const char* SERVER_URL = "YOUR_BASE44_URL";

// ---- Telegram Bot ----
String telegramBotToken = "YOUR_TELEGRAM_BOT_TOKEN";
String chatID = "YOUR_CHAT_ID";

// ---- Sensors ----
Adafruit_MPU6050 mpu;
const int mq3Pin = A0;  
const int irPin = D1;   // IR Sensor pin

// ---- Thresholds ----
const float IMPACT_THRESHOLD = 120.0; // for accident
const int DROWSY_THRESHOLD = 100;     // IR sensor
int drowsyCount = 0;

WiFiClient client;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // WiFi Connection
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi!");

  // MPU setup
  if (!mpu.begin()) {
    Serial.println("MPU6050 not found!");
    while (1);
  }

  pinMode(mq3Pin, INPUT);
  pinMode(irPin, INPUT);
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Calculate acceleration magnitude
  float mag = sqrt(a.acceleration.x * a.acceleration.x +
                   a.acceleration.y * a.acceleration.y +
                   a.acceleration.z * a.acceleration.z);

  int mq3Value = analogRead(mq3Pin);
  int irValue = digitalRead(irPin);

  Serial.print("Accel mag: ");
  Serial.println(mag);
  Serial.print("MQ3: ");
  Serial.println(mq3Value);

  // ---- Accident Detection ----
  if (mag > IMPACT_THRESHOLD) {
    Serial.println("🚨 Accident Detected!");
    sendBase44Data(mag, mq3Value, "Accident Detected");
    sendTelegram("🚨 Accident Detected! Please check immediately.");
  }

  // ---- Drowsiness Detection ----
  if (irValue == LOW) {
    drowsyCount++;
    if (drowsyCount > DROWSY_THRESHOLD) {
      Serial.println("😴 Drowsiness Detected!");
      sendBase44Data(mag, mq3Value, "Drowsiness Detected");
      sendTelegram("😴 Drowsiness detected! Please stay alert!");
      drowsyCount = 0;
    }
  } else {
    drowsyCount = 0;
  }

  delay(500);
}

// ---- Function: Send data to Base44 ----
bool sendBase44Data(float impact, int mq3, String status) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected!");
    return false;
  }

  HTTPClient http;
  http.begin(client, SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("api_key", "YOUR_BASE44_API_KEY");

  StaticJsonDocument<300> json;
  json["impact_magnitude"] = impact;
  json["alcohol_level"] = mq3;
  json["helmet_status"] = status;
  String payload;
  serializeJson(json, payload);

  int httpCode = http.POST(payload);
  Serial.print("Base44 POST code: ");
  Serial.println(httpCode);
  http.end();
  return (httpCode == 200);
}

// ---- Function: Send Telegram Message ----
bool sendTelegram(String message) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected!");
    return false;
  }

  HTTPClient http;
  String url = "https://api.telegram.org/bot" + telegramBotToken + "/sendMessage?chat_id=" + chatID + "&text=" + message;
  http.begin(client, url);
  int httpCode = http.GET();
  Serial.print("Telegram sent: ");
  Serial.println(httpCode);
  http.end();
  return (httpCode == 200);
}
