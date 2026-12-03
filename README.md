# 🚗 ESP32 Wi-Fi Controlled Smart Car with Battery Monitoring

An ESP32-based wireless robotic car featuring a browser-based control interface, PWM motor-speed adjustment, directional movement, and battery monitoring. The ESP32 creates its own Wi-Fi access point, allowing a phone or computer to control the vehicle without requiring an external router.

The web interface includes a directional control pad, speed slider, battery-voltage display, battery-percentage indicator, and low-battery LED warning.

## ✨ Features

- 📶 ESP32 Wi-Fi access-point operation
- 🌐 Browser-based remote-control interface
- ⬆️ Forward and backward movement
- ↔️ Left and right steering
- 🛑 Stop control
- 🎚️ Adjustable motor speed using PWM
- 🔋 Battery-voltage measurement
- 📊 Estimated battery-percentage display
- 🚨 Low-battery warning using the onboard LED
- 📱 Mobile-friendly control interface
- ⌨️ Keyboard controls for desktop browsers
- 🔄 Periodic battery-status updates
- ⚡ Non-blocking main-loop timing for periodic tasks

## 🧰 Hardware Requirements

| Component | Quantity |
|---|---:|
| ESP32 development board | 1 |
| MX1508 dual motor driver | 1 |
| DC geared motors | 2 or 4, depending on chassis |
| Robot chassis and wheels | 1 set |
| Battery pack | 1 |
| Battery-voltage divider | 1 |
| Jumper wires | As required |
| Power switch and suitable connectors | As required |

## 🔌 Pin Configuration

| Component | ESP32 GPIO |
|---|---:|
| Motor driver IN1 | GPIO 25 |
| Motor driver IN2 | GPIO 26 |
| Motor driver IN3 | GPIO 27 |
| Motor driver IN4 | GPIO 14 |
| Battery voltage input | GPIO 34 |
| Built-in LED | GPIO 2 |

The firmware uses four PWM channels to control motor-driver inputs.

### Battery measurement

The code assumes a battery-voltage divider ratio of 3, followed by a software calibration factor of 1.094.

The voltage is estimated using:

\[
V_{\text{battery}} =
\frac{\text{ADC}}{4095}\times 3.3\times 3\times 1.094
\]

The battery percentage is mapped to a nominal 2-cell lithium battery voltage range of 6.8–8.4 V.

**Important:** These values must be calibrated against a multimeter and the actual battery configuration. Ensure the voltage divider keeps GPIO 34 within its safe input-voltage range.

## 📡 Wi-Fi Configuration

The ESP32 creates the following access point:

| Setting | Value |
|---|---|
| SSID | `ESP32_Black` |
| Password | `12345678` |
| IP address | `192.168.4.1` |
| Web server port | `80` |

### Connection steps

1. Power on the ESP32 car.
2. Open Wi-Fi settings on your phone or computer.
3. Connect to `ESP32_Black`.
4. Enter the password `12345678`.
5. Open a browser.
6. Navigate to `http://192.168.4.1`.
7. Use the directional controls to move the car.

Your phone may display a message that the Wi-Fi network has no internet access. This is expected because the ESP32 provides a local control network.

## 🎮 Control Interface

| Control | Action |
|---|---|
| Up arrow | Move forward |
| Down arrow | Move backward |
| Left arrow | Turn left |
| Right arrow | Turn right |
| Center stop button | Stop the motors |
| Speed slider | Adjust PWM motor speed |
| Spacebar | Stop the car |

The movement buttons are designed for press-and-release operation. The interface sends a stop command when a directional control is released.

## 🔋 Battery Monitoring

The firmware samples the battery input periodically and averages 20 ADC readings.

The dashboard displays:

- Estimated battery voltage
- Estimated battery percentage
- A visual battery-level bar
- A color-coded battery indicator
- A low-battery warning through the onboard LED

The current low-battery threshold is **20%**.

The percentage is an approximate voltage-based estimate, not a direct measurement of remaining battery capacity. Battery chemistry, load, voltage sag, divider tolerance, and calibration affect the result.

## 💻 Software Requirements

- Arduino IDE
- ESP32 board support package
- ESPAsyncWebServer library
- AsyncTCP library

The sketch includes:

```cpp
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
```

The supplied code uses the ESP32 Arduino Core 2.x LEDC API. ESP32 Arduino Core 3.x uses a different LEDC API, so compatibility changes may be needed when compiling with a newer core.

## 🚀 Installation

1. Install Arduino IDE and ESP32 board support.
2. Install ESPAsyncWebServer and its required AsyncTCP dependency.
3. Open the car firmware sketch.
4. Confirm the motor-driver wiring and battery-divider configuration.
5. Select your ESP32 board and serial port.
6. Upload the firmware.
7. Open Serial Monitor at `115200` baud.
8. Connect to the `ESP32_Black` Wi-Fi network.
9. Open `http://192.168.4.1`.
10. Test each motor direction with the wheels lifted off the ground.

## 🌐 Web Server Endpoints

| Endpoint | Method | Purpose |
|---|---|---|
| `/` | GET | Load the control dashboard |
| `/forward` | GET | Move forward |
| `/backward` | GET | Move backward |
| `/left` | GET | Turn left |
| `/right` | GET | Turn right |
| `/stop` | GET | Stop all motors |
| `/speed?value=128` | GET | Set PWM speed from 0–255 |
| `/battery` | GET | Retrieve battery voltage and percentage |

## ⚠️ Safety and Limitations

- Use a motor driver; never power motors directly from ESP32 GPIO pins.
- Connect the motor supply and ESP32 ground appropriately.
- Verify the motor driver's voltage and current ratings.
- Calibrate the battery-voltage divider before relying on its readings.
- The low-battery percentage is an estimate and should not be used as a safety-critical battery monitor.
- The onboard LED pin may vary between ESP32 development boards.
- The control endpoints do not implement authentication. Anyone connected to the access point may be able to control the car.
- Browser disconnection or loss of communication should be tested to ensure the vehicle stops safely.

## 🔮 Future Improvements

- Add a communication-loss timeout that stops the motors.
- Add authentication to the web interface.
- Add an emergency-stop switch.
- Improve battery calibration and low-voltage protection.
- Add wheel encoders for speed measurement.
- Add obstacle detection using ultrasonic or IR sensors.
- Add camera streaming or telemetry.
- Add an improved battery-management system.

## 👨‍💻 Author

**Sudhev A Arappuzhakkal**

Electronics Engineering | ESP32 | Embedded Systems | Robotics | IoT

---

*Built for robotics development, embedded control experiments, and wireless vehicle prototyping.*

# 🚗 ESP32 Wi-Fi Joystick RC Car

A Wi-Fi-controlled robotic car built using an ESP32 microcontroller and an MX1508 dual motor driver. The car is controlled through a browser-based virtual joystick, allowing wireless directional control from a smartphone, tablet, or computer.

## ✨ Features

- 🎮 Interactive virtual joystick
- 📡 ESP32 Wi-Fi Access Point mode
- 📱 Browser-based control interface
- ⬆️ Forward and backward movement
- ↔️ Left and right turning
- ↗️ Diagonal movement
- ⚡ Adjustable motor speed using PWM
- 🛑 Emergency stop button
- 🌐 No separate mobile application required

## 🧰 Hardware Requirements

| Component | Purpose |
|---|---|
| ESP32 development board | Main controller and Wi-Fi interface |
| MX1508 dual motor driver | Controls the DC motors |
| 2 DC geared motors | Drives the car |
| Robot car chassis | Mechanical platform |
| Suitable battery pack | Powers the motors and electronics |
| Voltage regulator, if required | Provides the correct supply voltage |
| Jumper wires | Electrical connections |

## 🔌 Pin Connections

### ESP32 to MX1508

| ESP32 GPIO | MX1508 Input |
|---|---|
| GPIO 25 | IN1 |
| GPIO 26 | IN2 |
| GPIO 27 | IN3 |
| GPIO 14 | IN4 |
| GND | GND |

Connect the motors to the motor driver's output terminals according to the driver's documentation.

**Important:** The motor driver, ESP32, and power supply must share a common ground. Do not power DC motors directly from ESP32 GPIO pins.

## 💻 Software Requirements

- Arduino IDE
- ESP32 board support package
- ESP32 Arduino Core 2.x for the PWM API used in this sketch

The sketch uses these standard ESP32 libraries:

- `WiFi.h`
- `WebServer.h`

These are included with the ESP32 Arduino board package.

## ⚙️ Installation

1. Install the Arduino IDE.
2. Install ESP32 board support using Boards Manager.
3. Connect the ESP32 to your computer with a USB cable.
4. Open `ESP32_Joystick_RC_Car.ino`.
5. Select your ESP32 board and the correct COM port.
6. Upload the program.
7. Open Serial Monitor at `115200` baud.

## 📶 How to Connect

1. Power on the ESP32.
2. Open Wi-Fi settings on your smartphone or computer.
3. Connect to the Wi-Fi network:

   **SSID:** `ESP32_Joystick_Car`

   **Password:** `12345678`

4. Open a browser and visit:

   **http://192.168.4.1**

5. Drag the virtual joystick to control the car.
6. Release the joystick to send a stop command.
7. Adjust the speed slider to change motor PWM output.

Your device may display a message saying the Wi-Fi network has no internet connection. This is expected because the ESP32 creates a local network for control.

## 🎮 Control Functions

| Joystick Direction | Car Action |
|---|---|
| Up | Forward |
| Down | Backward |
| Left | Turn left |
| Right | Turn right |
| Up-left | Forward-left |
| Up-right | Forward-right |
| Down-left | Reverse-left |
| Down-right | Reverse-right |
| Release joystick | Stop |

The speed slider adjusts the PWM command from 0 to 255.

## 🧠 Working Principle

1. The ESP32 creates its own Wi-Fi network.
2. A phone or computer connects to that network.
3. The ESP32 hosts a web page containing a virtual joystick.
4. Joystick movements are converted into directional HTTP requests.
5. The ESP32 processes each request and generates PWM signals.
6. The MX1508 motor driver controls the DC motors.
7. Releasing the joystick sends a stop command.

## 🛠️ Troubleshooting

### The ESP32 Wi-Fi network is not visible
- Check that the ESP32 is powered correctly.
- Restart the board.
- Check Serial Monitor at 115200 baud.

### The control page does not open
- Confirm that you are connected to `ESP32_Joystick_Car`.
- Enter `http://192.168.4.1` in the browser.
- Disable automatic switching to mobile data if it interrupts the local connection.

### The motors move in the wrong direction
- Check the motor output wiring.
- Reverse the relevant motor's output connections or adjust the motor direction logic in the code.

### The motors do not move
- Verify the battery voltage and current capability.
- Check the common ground.
- Confirm the GPIO connections and MX1508 wiring.
- Test each motor and driver channel separately.

### PWM functions produce compilation errors
This sketch uses the classic ESP32 Arduino Core 2.x LEDC API. ESP32 Arduino Core 3.x uses a different LEDC API, so the PWM initialization and output calls may need to be adapted.

## ⚠️ Safety Notes

- Test the car with its wheels lifted before driving it on the floor.
- Use a battery compatible with your motor driver and motors.
- Never connect a battery voltage directly to an ESP32 GPIO.
- Add a physical power switch that can disconnect motor power.
- This prototype is not a safety-certified vehicle control system.
- Wireless control can be interrupted; do not operate near people, roads, or hazardous machinery.

## 🚀 Future Improvements

- Battery voltage and charge-status display
- Live motor telemetry
- Wi-Fi reconnection handling
- Configurable joystick sensitivity
- Speed presets
- Physical emergency-stop switch
- Obstacle detection using an ultrasonic sensor
- Camera-based FPV control

## 📂 Project Structure

```text
ESP32-Joystick-RC-Car/
├── ESP32_Joystick_RC_Car.ino
└── README.md
```

## 👨‍💻 Project Information

**Project:** ESP32 Wi-Fi Joystick RC Car  
**Controller:** ESP32  
**Motor Driver:** MX1508  
**Interface:** Browser-based virtual joystick  
**Communication:** Wi-Fi Access Point and HTTP

## 📄 License

This project may be adapted for personal learning, prototyping, and educational development. Add a suitable open-source license to the repository if you want to define reuse and redistribution terms.
