# MARVIN Gen 2: autonomous cleaning robot (ELC 2025)

MARVIN Gen 2 is an autonomous cleaning robot built for ELC 2025. An Arduino Mega 2560 drives the base motors and a BLDC cleaning motor through an ESC, and reads ultrasonic sensors and a BNO055 IMU. An ESP8266 links the robot to Firebase Realtime Database, so it can be driven from a web page over Wi-Fi.

## How it works

```
Web page (web/)  ->  Firebase Realtime Database  ->  ESP8266  --Serial3-->  Arduino Mega  ->  motors, ESC, LEDs
```

1. The web page writes a direction command and a speed to Firebase.
2. The ESP8266 listens to those values and forwards them to the Mega over serial (Serial3, 115200 baud).
3. The Mega sets the ESC speed and the direction outputs.

## Repository layout

| Folder | What is in it |
|---|---|
| `firmware/esp8266_firebase_bridge/` | **Main ESP8266 code.** Streams the command and speed from Firebase and sends them to the Mega. |
| `firmware/mega_controller/` | **Main Mega code.** Reads commands from the ESP8266 and drives the ESC and the direction LEDs. |
| `firmware/v2_firebase_client/` | A later version of the pair (`ESP8266_Firebase`, `ArduinoMega_ESC`) that signs in with a Firebase user. |
| `web/index.html` | The control page ("ESP8266 + Mega Control"). |
| `tests/WEBPAGECONTROLWITHSPEED/` | Base motors, BLDC and IMU, controlled from a web page with speed control. |
| `tests/spathtestingfinalised/`, `tests/spathtestingwithbldcmotor/` | Path tests with the BNO055 IMU and ultrasonic sensors, with and without the BLDC motor. |
| `tests/CODE_FOR_TEST1/` | Front, left and right ultrasonic sensor test. |
| `tests/Current_Sensor/` | Current sensor test (5 A module on A0). |
| `tests/ESP8266_firebase_test1/`, `tests/Arduino_Mega_firebase_test1/` | First Firebase link tests. |
| `tools/log_esp32_to_csv.py` | Logs current readings from a board over serial into `esp32_log.csv`. A sample log is included. |
| `docs/` | Wiring and setup notes (`wiring_and_setup.md`) and the board guide and pinouts PDF. |

## Getting started

1. Install the Arduino IDE with the ESP8266 board package. You also need the `Servo`, `Firebase_ESP_Client`, `Adafruit_BNO055` and `Ultrasonic` libraries.
2. In the ESP8266 sketch, fill in your Wi-Fi network, Firebase API key, and the Firebase user's email and password. They are placeholders (`YOUR_...`) in this repository. Use a **2.4 GHz** hotspot, since the ESP8266 cannot join 5 GHz networks.
3. Flash `firmware/mega_controller` to the Mega and `firmware/esp8266_firebase_bridge` to the ESP8266.
4. Connect the ESP8266 to the Mega's Serial3, open `web/index.html`, and send commands.

See `docs/wiring_and_setup.md` for the wiring.
