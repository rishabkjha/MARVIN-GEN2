# 🚀 Firebase-Controlled Robot using Arduino Mega + ESP8266

Control your robot using Firebase over Wi-Fi! The ESP8266 connects to Firebase and sends commands to the Arduino Mega to control direction LEDs and ESC motor.

---

## 🔧 What You Need

- Arduino Mega 2560  
- ESP8266 (e.g., ESP-01 or NodeMCU)  
- CH340 + DIP Switch board  
- 4 LEDs for direction  
- ESC + Motor (optional)  
- Jumper wires  
- **2.4GHz Hotspot (NOT 5GHz)**

---

## 📶 Wi-Fi Note

Before powering on:
- Turn on a **2.4GHz mobile hotspot**  
- Name: anything (e.g., `Jay's Galaxy S22+`)  
- Password: set as required in code  
- Make sure ESP connects to this hotspot

---

## 🔌 Wiring Connections(no physical connections)

⚠️ **Do NOT use TX0 or RX0** on Mega.  
Just toggle the **onboard switch** to switch **TXD0/RXD0 → TXD3/RXD3**  
→ No extra wires needed for this.

---

## 🎛 DIP Switch Settings

### 1. Upload Code to ESP8266

- SW5 = ON  
- SW6 = ON  
- SW7 = ON  
- Others = OFF
- TDX0 AND RXD0 to be set
Upload via Arduino IDE (Board: **Generic ESP8266 Module**)

---

### 2. Upload Code to Arduino Mega

- SW1 = ON  
- SW2 = ON  
- SW3 = ON  
- SW4 = ON  
- Others = OFF
- TDX0 AND RXD0 to be set
Upload Mega code via Arduino IDE (Board: **Arduino Mega 2560**)

---

### 3. Run the System (ESP ↔ Mega)

- SW1 = ON  
- SW2 = ON  
- Others = OFF

Flip onboard **TXD0/RXD0 switch** to **TXD3/RXD3** mode.

---

## ✅ Final Steps

1. Power on the system  
2. Wait for **10–20 seconds**  
3. Check if ESP is connected to your **2.4GHz hotspot**  
   (Name(LIKE- ESP) should appear as connected device in hotspot settings)

That’s it — commands from Firebase will now control your robot.

---

## 👨‍💻 Made By

**Jay Dhamija**  
Mars Society | Thapar University | 2025  

🔗 [LinkedIn](https://www.linkedin.com/in/jaydhamija)  
🐙 [GitHub](https://github.com/jaydhamija)  
📧 jaydhamija@email.com

