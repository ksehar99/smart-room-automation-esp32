# IoT-Based Smart Room Environment & Safety System

An advanced, industrial-grade automation system built on the **ESP32 DevKit** that leverages dual-core processing to optimize energy consumption and enforce environmental safety in real-time.

---

## Key Features
* **Directional Occupancy Tracking:** Uses dual-sensor sequential logic to maintain an exact "People Count," keeping appliances active only when the room is occupied.
* **Adaptive Climate Control:** Dynamically scales fan speed via an 8-bit PWM duty cycle based on a computed Multi-Variable Heat Index.
* **Safety-First Priority Override:** Instantly halts environmental comfort operations during gas detection to trigger an independent SOS alarm pattern.
* **Cloud Synchronization:** Full remote telemetry logging and manual override capabilities via the **Blynk IoT Ecosystem**.
* **State Retention:** Preserves system states inside non-volatile **EEPROM** to recover seamlessly from power failures.

---

## Hardware & Pin Configuration
The system core utilizes the ESP32 microcontroller mapped to the following peripherals:

| Component | Function | ESP32 GPIO | Protocol / Signal Type |
| :--- | :--- | :--- | :--- |
| **DHT11 / DHT22** | Temperature & Humidity Sensing | GPIO 4 | Digital Single-Bus |
| **MQ2 Sensor** | Gas & Smoke Detection | GPIO 34 / 23 | 12-bit ADC / Digital |
| **IR Entrance & Exit** | Directional Occupancy Pulse | GPIO 25 & 26 | Digital Input (Pull-Up) |
| **SSD1306 OLED Screen**| Local Telemetry Dashboard | GPIO 21 & 22 | I2C (SDA / SCL) |
| **Relay Module** | High-Voltage Light Isolation | GPIO 27 | Digital Output |
| **L298N Motor Driver** | Variable DC Fan Control | GPIO 32 | Hardware PWM (8-bit) |
| **Active Buzzer & LED**| Emergency SOS Hazard Alert | GPIO 15 & 2 | Digital Output |

---

## Simulation & Prototyping
Before physical deployment, this system was fully stress-tested on the Wokwi simulation platform to validate firmware state machines under edge-case hazard conditions.

* **Virtual Prototyping Link:** [View Wokwi Simulation](https://wokwi.com/projects/462242879931843585)
* *Note: In the simulated environment, tactile pushbuttons simulate the IR sensor sequences, and a servo motor is deployed to visualize the active PWM duty cycles.*

<img width="450" height="auto" alt="Physical Hardware Setup" src="https://github.com/user-attachments/assets/37a121e3-7df1-4680-96de-37cea51eebaf" />

---

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## Contributors
[Tuba Naushad](https://linkedin.com/in/tuba-naushad-6a4552253)   
[Khadija Sehar](https://linkedin.com/in/khadija17)  
[Tahir Ali](https://linkedin.com/in/-tahirali)  
