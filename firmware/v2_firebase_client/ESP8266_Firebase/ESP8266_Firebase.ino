#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <Firebase_ESP_Client.h>

#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

#define API_KEY "YOUR_API_KEY"
#define DATABASE_URL "https://marvin-gen2.web.app/"
#define USER_EMAIL "YOUR_USER_EMAIL"
#define USER_PASS "YOUR_USER_PASS"

UserAuth user_auth(API_KEY, USER_EMAIL, USER_PASS);
FirebaseApp app;
WiFiClientSecure ssl_client;
AsyncClient aClient(ssl_client);
RealtimeDatabase db;

void processData(AsyncResult &res);

void setup() {
  Serial.begin(9600); // To Arduino Mega
  Serial.println("ESP Started");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected.");

  ssl_client.setInsecure();
  ssl_client.setTimeout(1000);
  ssl_client.setBufferSizes(4096, 1024);

  initializeApp(aClient, app, getAuth(user_auth), processData, "authTask");
  app.getApp<RealtimeDatabase>(db);
  db.url(DATABASE_URL);

  db.stream(aClient, "/command", processData, "cmdStream");
}

void loop() {
  app.loop();
}

void processData(AsyncResult &res) {
  if (!res.isResult()) return;
  if (res.available()) {
    auto rtdb = res.to<RealtimeDatabaseResult>();

    String path = rtdb.path();
    String data = rtdb.to<String>();

    Serial.print("Update: ");
    Serial.print(path);
    Serial.print(" = ");
    Serial.println(data);

    if (path == "/led1") {
      Serial.println(data == "true" ? "L1_ON" : "L1_OFF");
    } else if (path == "/led2") {
      Serial.println(data == "true" ? "L2_ON" : "L2_OFF");
    } else if (path == "/led3") {
      Serial.println(data == "true" ? "L3_ON" : "L3_OFF");
    } else if (path == "/led4") {
      Serial.println(data == "true" ? "L4_ON" : "L4_OFF");
    } else if (path == "/slider") {
      int speed = data.toInt();
      if (speed >= 1000 && speed <= 2000) {
        Serial.print("SPEED:");
        Serial.println(speed);
      }
    }
  }

  if (res.isError()) {
    Serial.printf("Error: %s\n", res.error().message().c_str());
  }
}
