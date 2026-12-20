# ☀️ Smart Solar Tracker Network

An ESP32-based dual-axis solar tracking system with automatic
light detection, real-time electrical monitoring and an
interactive Wi-Fi dashboard.

Developed for the Linear Circuit Analysis course at
Ghulam Ishaq Khan Institute (GIKI).

## 🏆 Achievement

Awarded 2nd Position in Poster Design by the
Dean of Electrical Engineering.

## Project Overview

![Smart Solar Tracker](Project.JPG)

## Key Features

- Automatic dual-axis solar tracking
- Four LDR-based light sensors
- Horizontal and vertical servo movement
- Real-time voltage, current and power monitoring
- Interactive Wi-Fi dashboard
- Automatic and manual control modes
- Standalone battery-powered operation

## Hardware Components

| Component | Quantity |
|---|---:|
| ESP32 | 1 |
| Solar Panel | 1 |
| LDR Sensors | 4 |
| SG90 Servo | 1 |
| MG90 Servo | 1 |
| INA219 Sensor | 1 |
| Buck Converter | 1 |
| 4V Batteries | 2 |
| Pan-Tilt Bracket | 1 |

## Wiring and Hardware Setup

### 1. ESP32 Pin Configuration

| Component | ESP32 Pin |
|---|---|
| LDR 1 - Near Left | GPIO 34 |
| LDR 2 - Near Right | GPIO 35 |
| LDR 3 - Far Left | GPIO 36 (VP/SP) |
| LDR 4 - Far Right | GPIO 39 (VN/SN) |
| Bottom Servo (Pan) | GPIO 18 |
| Upper Servo (Tilt) | GPIO 19 |
| INA219 SDA | GPIO 32 |
| INA219 SCL | GPIO 33 |
| Sensor Power | 3.3V |
| Common Ground | GND |

### 2. LDR Sensor Connections

Each LDR is connected in a voltage divider configuration
with a fixed resistor. A 10kΩ resistor is a starting value;
adjust it according to the LDR and lighting conditions.

Repeat this circuit for all four LDR sensors.

```text
        ESP32 3.3V
             |
           [LDR]
             |
             +-------- ESP32 ADC Pin
             |
         [Resistor]
             |
            GND
```

As light intensity increases, LDR resistance decreases,
causing the ADC voltage and digital reading to increase.

All four sensors use ADC1 pins to allow analog sensing
while ESP32 Wi-Fi is active.

### 3. LDR Placement

```text
             SOLAR PANEL
              PAN/TILT
                  |
    +---------------------------+
    |                           |
    | LDR 1               LDR 2 |
    |                           |
    |          ESP32            |
    |          INA219           |
    |                           |
    | LDR 3               LDR 4 |
    |                           |
    +---------------------------+
```

Mount the solar panel at the center of one edge of the
base so that the 180-degree servo can face all four
sensor regions.

### 4. Servo Motor Connections

| Wire | Bottom Servo SG90 | Upper Servo MG90 |
|---|---|---|
| Orange - Signal | GPIO 18 | GPIO 19 |
| Red - Power | External 5V | External 5V |
| Brown - Ground | Common GND | Common GND |

The bottom servo controls horizontal movement (pan).
The upper servo controls vertical movement (tilt).

Both motors receive 50 Hz PWM control signals.

Default position: 90° pan and 90° tilt.

| Sensor Region | Pan Angle | Tilt Angle |
|---|---:|---:|
| LDR 1 | 25° | 30° |
| LDR 2 | 155° | 50° |
| LDR 3 | 60° | 130° |
| LDR 4 | 120° | 150° |

Angles may require adjustment depending on the physical
orientation and mechanical limits of the servo bracket.

### 5. INA219 Sensor Connections

| INA219 Pin | Connection |
|---|---|
| VCC | ESP32 3.3V |
| GND | Common GND |
| SDA | ESP32 GPIO 32 |
| SCL | ESP32 GPIO 33 |
| VIN+ | Solar Panel Positive |
| VIN- | Load Resistor |

INA219 I2C address: 0x40.

The firmware assumes a 0.1Ω shunt resistor (R100).

Connect the solar panel circuit as follows:

```text
Solar Panel (+)
       |
   INA219 VIN+
       |
  Internal Shunt
       |
   INA219 VIN-
       |
  Load Resistor
       |
Solar Panel (-) ---- Common GND
```

Choose a load resistor with suitable resistance and power
rating for the solar panel.

Without a load, the panel voltage can be measured, but
current and useful output power will be approximately zero.

### 6. Buck Converter and Power Supply

A compatible battery pack with sufficient voltage and
current capacity supplies the DC-DC buck converter.

```text
Battery Pack (~8V)
        |
   Buck Converter
        |
   Regulated 5V
        |
        +------- Bottom Servo
        |
        +------- Upper Servo
        |
        +------- ESP32 5V/VIN
                    |
                  3.3V
                    |
                    +--- LDR Circuits
                    |
                    +--- INA219 VCC
```

The following grounds must be connected together:

- Battery negative and buck converter ground
- ESP32 GND
- Both servo motor grounds
- All LDR voltage divider grounds
- INA219 GND
- Solar panel negative

### Power Supply Precautions

- Adjust the buck converter to 5V before connecting hardware.
- Use a supply capable of handling servo starting and stall currents.
- Do not power the servo motors from the ESP32 3.3V pin.
- Do not connect 8V directly to the servo motors.
- Do not apply 5V to ESP32 ADC or GPIO pins.
- Disconnect external ESP32 power before powering it via USB.
- Switch off power before modifying the wiring.
- Check servo mechanical limits before enabling automatic tracking.

## Software Installation

1. Download SmartSolarTrackerWiFi.ino from this repository.
2. Install Arduino IDE.
3. Install the ESP32 board package by Espressif Systems
   (Arduino ESP32 core version 3.x).
4. Select the appropriate ESP32 development board.
5. Open the Arduino sketch.
6. Connect the ESP32 through USB.
7. Select the appropriate COM port.
8. Compile and upload the firmware.
9. Open Serial Monitor at 115200 baud.

### Required Libraries

- Arduino.h
- WiFi.h
- WebServer.h
- Wire.h

All required libraries are included with the ESP32 Arduino
core. No additional third-party libraries are required
for this firmware.

## Accessing the Wi-Fi Dashboard

1. Power on the completed solar tracker.
2. Open Wi-Fi settings on a laptop or smartphone.
3. Connect to the ESP32 access point.

Wi-Fi Name: Smart-Solar-Tracker

Default Password: Solar1234

4. Open a web browser and visit:

   http://192.168.4.1

5. The dashboard provides:

   - Real-time readings of all four LDRs
   - Solar panel voltage, current and power
   - Commanded pan and tilt angles
   - Interactive top-view visualization
   - Automatic tracking mode
   - Manual direction selection
   - Home position control

The dashboard runs locally on the ESP32 and does not
require an internet connection.

## Testing Procedure

1. Verify the regulated 5V power supply.
2. Check the ESP32 3.3V sensor supply.
3. Confirm that both servos initialize correctly.
4. Shine a flashlight on each LDR individually.
5. Verify that the panel moves towards the selected region.
6. Illuminate the solar panel and check INA219 readings.
7. Test manual and automatic modes using the dashboard.

## Engineering Concepts

- Kirchhoff's Voltage Law (KVL)
- Kirchhoff's Current Law (KCL)
- Ohm's Law
- Voltage Divider Circuits
- Analog-to-Digital Conversion (ADC)
- Pulse Width Modulation (PWM)
- I2C Communication
- DC-DC Voltage Conversion

## Technologies Used

- ESP32
- Arduino C++
- HTML, CSS and JavaScript
- Embedded Systems
- Internet of Things (IoT)

## Project Documentation

- [IEEE Technical Report](IEEE_Solar_Tracker_Report_Final.docx)
- [Project Presentation](Smart%20Solar%20Tracker%20ppt.pptx)
- [ESP32 Source Code](SmartSolarTrackerWiFi.ino)
- [Project Poster PDF](Smart_Solar_Tracker_Poster.pdf)

## Award-Winning Poster

![Project Poster](Poster.jpg)

## Project Team

- Muhammad Ahmed
- Fazal Karim Ahsan
- Bilal Ansar

## Future Improvements

- Maximum Power Point Tracking (MPPT)
- Cloud-based energy monitoring
- Battery charging and energy storage
- Weather-resistant mechanical structure
