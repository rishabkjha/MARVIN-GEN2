#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>

// ---------- WiFi Credentials ----------
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// ---------- Firebase Credentials ----------
#define API_KEY "YOUR_API_KEY"
#define DATABASE_URL "https://marvin-gen2-default-rtdb.asia-southeast1.firebasedatabase.app"
#define USER_EMAIL "YOUR_USER_EMAIL"
#define USER_PASSWORD "YOUR_USER_PASSWORD"

// ---------- Firebase Objects ----------
FirebaseData commandStream;
FirebaseData speedStream;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  Serial.begin(9600);  // Serial to Arduino Mega
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.println("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi Connected!");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.time_zone = +5.5;

  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  commandStream.setBSSLBufferSize(2048, 512);
  speedStream.setBSSLBufferSize(2048, 512);

  Serial.printf("Free heap after Firebase.begin(): %d bytes\n", ESP.getFreeHeap());

  // Start stream for /command
  if (!Firebase.RTDB.beginStream(&commandStream, "/command")) {
    Serial.println("❌ Command stream failed:");
    Serial.println(commandStream.errorReason());
  } else {
    Firebase.RTDB.setStreamCallback(&commandStream, commandCallback, streamTimeoutCallback);
    Serial.println("✅ Command stream initialized");
  }

  // Start stream for /speed
  if (!Firebase.RTDB.beginStream(&speedStream, "/speed")) {
    Serial.println("❌ Speed stream failed:");
    Serial.println(speedStream.errorReason());
  } else {
    Firebase.RTDB.setStreamCallback(&speedStream, speedCallback, streamTimeoutCallback);
    Serial.println("✅ Speed stream initialized");
  }
}

void loop() {
  if (!Firebase.ready()) {
    static unsigned long lastAttempt = 0;
    if (millis() - lastAttempt > 30000) {
      Serial.println("Reconnecting to Firebase...");
      Firebase.begin(&config, &auth);
      lastAttempt = millis();
    }
  }
}

// ---------- Stream Callbacks ----------

void commandCallback(FirebaseStream data) {
  if (data.dataType() == "string") {
    String cmd = data.stringData();
    Serial.print("Received CMD: ");
    Serial.println(cmd);
    Serial.println(cmd);  // Send to Mega
  } else {
    Serial.println("Unknown CMD type: " + data.dataType());
  }
}

void speedCallback(FirebaseStream data) {
  if (data.dataType() == "int") {
    int speed = data.intData();
    Serial.print("Received SPEED: ");
    Serial.println(speed);
    Serial.println(speed);  // Send to Mega
  } else {
    Serial.println("Unknown SPEED type: " + data.dataType());
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("⚠️ Firebase stream timed out. Reconnecting...");
  }
}
