# 🔥 GasGuard: IoT LPG Gas Leakage Detection System

An ESP32 and MQ-2 based LPG gas leak detector that warns people nearby with a red light and buzzer, and alerts the owner remotely on their phone through the **Blynk** IoT platform. It is built from low-cost, easily available components.

**Detect · Alert · Notify**

<p align="center">
  <img src="images/gasguardbanner.png" alt="GasGuard prototype" width="45%">
</p>

## Aim

To design and build an IoT-based LPG gas leakage detection system that alerts people nearby with a light and buzzer, and alerts the owner remotely on their mobile phone.

## Features

| Area | What it does |
| --- | --- |
| **Continuous sensing** | MQ-2 detects LPG and similar combustible gas; each reading is the average of 10 samples taken every 500 ms |
| **Local alarm** | Green LED when safe; red LED on, green off and buzzer beeping when a leak is detected |
| **Phone alerts** | Blynk event `gas_leak` sends a push notification, limited to one per minute |
| **Live dashboard** | Gas level and status (Safe / GAS LEAK) shown in the Blynk mobile app |
| **Hysteresis** | Two thresholds: alarm on at 1800, off below 1500, so it does not flicker |
| **Works offline** | LEDs and buzzer keep working even if Wi-Fi is down |
| **Warm-up** | 30 s sensor warm-up with a blinking green LED |
| **Auto-reconnect** | Reconnects to Wi-Fi and Blynk if the connection drops |

## How it works

```mermaid
flowchart LR
    A[MQ-2 sensor] --> B[Voltage divider<br/>10k + 22k]
    B --> C[ESP32<br/>reads GPIO34]
    C --> D[Green LED]
    C --> E[Red LED + buzzer]
    C -- Wi-Fi --> F[Blynk Cloud]
    F --> G[Owner's phone]
```

1. The MQ-2 is powered from the ESP32's 5 V (VIN) pin. Its analog output goes through a 10 kΩ / 22 kΩ divider, which brings about 5 V down to about 3.3 V, and is read on GPIO34.
2. The green LED (GPIO25), red LED (GPIO26) and buzzer (GPIO27) are outputs. Each LED has a 220 Ω resistor.
3. After a 30-second warm-up, the ESP32 averages 10 readings every 500 ms.
4. When the reading reaches the alarm threshold the system enters the alert state. It returns to safe only when the reading falls below a lower threshold.
5. The ESP32 sends the gas value and status to Blynk Cloud. In the alert state it also triggers the `gas_leak` event, which appears as a push notification.

### System states

| State | Condition | Output |
| --- | --- | --- |
| Safe | Reading below the lower threshold | Green LED on |
| Alert | Reading at or above the alarm threshold | Red LED, buzzer, phone notification |

## Hardware

| Component | Qty |
| --- | --- |
| ESP32 DevKit V1 | 1 |
| MQ-2 gas sensor module | 1 |
| Active buzzer module | 1 |
| LEDs (red and green) | 4 |
| Resistor 10 kΩ, 1/4 W | 2 |
| Resistor 22 kΩ, 1/4 W | 2 |
| Resistor 220 Ω, 1/4 W | 2 |
| Jumper wires (male-to-male x10, female-to-female x5) | 15 |
| Breadboard | 1 |
| USB cable | 1 |

Full list and notes: [`hardware/components.md`](hardware/components.md)

## Circuit

<p align="center">
  <img src="hardware/circuit-diagram.png" alt="GasGuard circuit diagram" width="90%">
</p>

| Device | ESP32 pin | Note |
| --- | --- | --- |
| MQ-2 analog output | GPIO34 | Through 10 kΩ / 22 kΩ divider |
| Green LED | GPIO25 | 220 Ω series resistor |
| Red LED | GPIO26 | 220 Ω series resistor |
| Buzzer | GPIO27 | Active buzzer |
| MQ-2 supply | VIN (5 V) | Common ground with the ESP32 |

## Results

The system was built and tested. Typical behaviour:

- **Clean air:** reading around 600, green LED stays on.
- **Gas near the sensor:** reading rises to around 2800, green LED turns off, red LED turns on, buzzer sounds and a phone notification is received.
- **Gas removed:** reading falls below the lower threshold and the system returns to safe with the green LED on.
- **Blynk app:** live gas level and status are displayed.
- **Wi-Fi off:** LEDs and buzzer still work.

Readings depend on your sensor, supply and environment, so calibrate the thresholds yourself.

## Blynk setup

1. Create a Blynk template named **GasGuard**.
2. Add datastreams: **V0** (Integer, gas value) and **V1** (String, status).
3. Add an event with the code `gas_leak` and enable notifications.
4. Build a dashboard with a gauge or chart on V0 and a label on V1.
5. Create a device from the template and copy its Template ID and Auth Token.

## Firmware setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software), the **ESP32** board package and the **Blynk** library.
2. Open `firmware/GasGuard/GasGuard.ino` and replace the placeholders at the top with your own Blynk template ID, template name and auth token, plus your Wi-Fi name and password.
3. Select your ESP32 board and port, and upload.
4. Open the Serial Monitor at **115200** baud to watch status messages.
5. Wait for the warm-up to finish. The green LED stops blinking and stays on when it is safe.

The ESP32 only connects to **2.4 GHz** Wi-Fi. If you use a phone hotspot, make sure it is on 2.4 GHz.

## Security

The code in this repo only contains placeholders. After you add your real Blynk token and Wi-Fi password to your local copy, do not commit or push that version. If you ever pushed them by accident, regenerate the token in Blynk and change the Wi-Fi password.

## Safety disclaimer

GasGuard is an educational prototype, not a certified safety device. MQ-series sensors drift with temperature, humidity and age. Do not rely on it as your only protection against gas leaks. If you smell gas, open windows, avoid switches and flames, leave the area and call your gas provider or emergency services.

## Future scope

- [ ] Automatic gas-valve shut-off
- [ ] Exhaust fan control to clear the leaked gas
- [ ] SMS or call alerts to multiple devices
- [ ] Battery backup for power cuts
- [ ] Sensor calibration routine
- [ ] Custom PCB and enclosure

## Tech

ESP32, Arduino framework (C++), Blynk IoT.

## License

Distributed under the MIT License. See [`LICENSE`](LICENSE) for more information.
