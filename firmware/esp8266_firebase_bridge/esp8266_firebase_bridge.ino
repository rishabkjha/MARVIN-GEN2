#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define API_KEY "YOUR_API_KEY"
#define DATABASE_URL "https://marvin-41a93-default-rtdb.firebaseio.com"
#define USER_EMAIL "YOUR_USER_EMAIL"
#define USER_PASSWORD "YOUR_USER_PASSWORD"

FirebaseData commandStream;
FirebaseData speedStream;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  Serial.begin(115200);

  Serial.println("ESP_BOOTING");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("ESP_CONNECTING_WIFI");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  Serial.println("ESP_WIFI_CONNECTED");
  Serial.println("ESP_IP:" + WiFi.localIP().toString());

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.time_zone = +5.5;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  commandStream.setBSSLBufferSize(2048, 512);
  speedStream.setBSSLBufferSize(2048, 512);

  if (Firebase.RTDB.beginStream(&commandStream, "/marvinBot/command")) {
    Firebase.RTDB.setStreamCallback(&commandStream, commandCallback, streamTimeoutCallback);
    Serial.println("ESP_COMMAND_STREAM_READY");
  } else {
    Serial.println("ESP_COMMAND_STREAM_FAIL:" + commandStream.errorReason());
  }

  if (Firebase.RTDB.beginStream(&speedStream, "/marvinBot/speed")) {
    Firebase.RTDB.setStreamCallback(&speedStream, speedCallback, streamTimeoutCallback);
    Serial.println("ESP_SPEED_STREAM_READY");
  } else {
    Serial.println("ESP_SPEED_STREAM_FAIL:" + speedStream.errorReason());
  }

  Serial.println("ESP_SETUP_DONE");
}

void loop() {}

void commandCallback(FirebaseStream data) {
  if (data.dataType() == "string") {
    String cmd = data.stringData();
    Serial.println("CMD:" + cmd);
  }
}

void speedCallback(FirebaseStream data) {
  if (data.dataType() == "int") {
    int speed = data.intData();
    Serial.println("SPD:" + String(speed));
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("ESP_STREAM_TIMEOUT");
  }
}
