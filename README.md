# L200 Nexus ACP Firmware

ESP32-based Automotive Control Platform (ACP) for the 1981 Mitsubishi L200 Sport.

The goal of this project is to provide a modern Bluetooth LE vehicle controller with support for remote locking, ignition control, engine starting, lighting, OTA updates and a companion Flutter application.

---

## Features

### Bluetooth Low Energy (BLE)

- Stable BLE advertising
- Custom GATT service
- Vehicle command interface
- Live vehicle status notifications

### Vehicle Control

- Lock
- Unlock
- Ignition On / Off
- Engine Start
- Headlights

### RGB Status System

- Boot animation
- BLE advertising
- Connected indication
- Lock / Unlock effects
- Engine running
- Fault indication
- App-controlled color, effect, speed, brightness, and automatic mode

### Connectivity

- Wi-Fi Access Point
- HTTP API
- OTA partition layout (the OTA manager is not implemented)

### Sensor Telemetry

- ADS1115 intake and water-pump NTC readings (pump calibration is provisional)
- ADS1115 oil-pressure reading (condition the sender output before connection)
- DS18B20 coolant-reference probe
- Conditioned battery-voltage input
- MMA8452Q tilt status and saved level calibration

### Security

- Command validation
- Authentication is not implemented

---

# Hardware

Current development platform

- ESP32-C6 DevKit-compatible target (`esp32-c6-devkitm-1`)
- 4-Channel Relay Module
- 12V Vehicle Electrical System

The C6 hardware map is documented in [docs/PINOUT.md](docs/PINOUT.md).
Firmware supports the MMA8452Q tilt sensor, ADS1115 coolant/oil inputs, a
DS18B20 coolant-reference probe, and protected battery-voltage sampling.
The water-pump NTC curve remains provisional until that sender is calibrated.

---

# Repository Structure

```text
include/
lib/
src/
docs/
hardware/
platformio.ini
```

---

# Companion Application

The Flutter application is maintained separately:

**L200-Nexus-App**

---

# Documentation

- Architecture
- BLE API
- Relay Mapping
- RGB Scenes
- Wiring
- Pinout
- Project summary

---

# Development Status

Current Version

**v2.4.0**

Working

- BLE
- Vehicle Controller
- Relay Manager
- Wi-Fi AP
- OTA partition layout
- RGB status and manual lighting controls
- BLE and Wi-Fi sensor telemetry
- Persisted tilt calibration

Requires hardware verification before vehicle use

- Sensor curves and pressure scaling against the installed senders
- Battery divider calibration and automotive transient protection
- Relay and input conditioning on the installed vehicle harness
- BLE authentication
- Engine-running feedback, fault monitoring, and OTA implementation

The reported engine-running state currently follows the start command, not
engine sensor feedback. Do not rely on this development firmware for engine
protection or unattended vehicle operation.

---

# Roadmap

- Secure BLE pairing
- OTA improvements
- Diagnostic Trouble Codes
- CAN expansion
- Mobile App enhancements
- PCB controller design

---

# License

MIT License

---
