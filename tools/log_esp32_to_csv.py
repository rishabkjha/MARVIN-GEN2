import serial
import csv
import time

# === CONFIGURATION ===
PORT = "COM21"           # Change this to your ESP32's actual port
BAUDRATE = 115200
CSV_FILE = "esp32_log.csv"

def main():
    try:
        ser = serial.Serial(PORT, BAUDRATE, timeout=1)
        print(f"Listening on {PORT} at {BAUDRATE} baud...")
        time.sleep(2)  # Allow ESP32 to reset
    except serial.SerialException as e:
        print(f"Failed to open {PORT}: {e}")
        return

    with open(CSV_FILE, 'w', newline='') as f:
        writer = csv.writer(f)
        header_written = False
        headers = []

        try:
            while True:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if not line:
                    continue

                print(line)

                # Write CSV header if found
                if not header_written and "Timestamp" in line:
                    headers = line.split(',')
                    writer.writerow(headers)
                    f.flush()
                    header_written = True
                    continue

                # Write data if line matches header length
                if header_written:
                    data = line.split(',')
                    if len(data) == len(headers):
                        writer.writerow(data)
                        f.flush()
                    else:
                        print("Skipped malformed line:", data)

        except KeyboardInterrupt:
            print("\nLogging stopped by user.")
        except Exception as e:
            print("Unexpected error:", e)
        finally:
            ser.close()
            print("Serial port closed.")

if __name__ == "__main__":
    main()
