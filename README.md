# L200 Nexus ACP Firmware

## Selected controller

L200 firmware: NodeMCU-32S / classic ESP32. Build environment nodemcu32s. Existing safety gates remain disabled until hardware verification.

Hardware allocation: L200 → NodeMCU-32S; ATEA → ESP32-C6 Nano. Apps are project-specific; neither board nor APK is interchangeable with the other project. Verify chip identity and wiring before writing firmware.

ESP32-based Automotive Control Platform (ACP) for the 1981 Mitsubishi L200 Sport.

The goal of this project is to provide a modern Bluetooth LE vehicle controller with support for remote locking, ignition control, engine starting, lighting, OTA updates and a companion Flutter application.

---

## Current implementation status

This firmware targets NodeMCU-32S. See [safety and protocol 2](docs/SECURITY.md) before building or installing. The app's C6/ADS1115 profile is a different controller target.

Implemented in this candidate: authenticated/bonded BLE writes, HMAC commands with shared one-use challenge over BLE and HTTP, per-device NVS credentials, queued BLE dispatch, STOP_ENGINE, periodic status, early relay output preload, pulse exclusion and starter cancellation/timeout. Remote starting is disabled until installer-verified hardware interlocks and engine sensing are configured.

Battery/coolant acquisition is unavailable and reported invalid. GPIO34 reporting is gated pending electrical verification. OTA and FaultManager are empty stubs, not working update or fault logging features. RGB has scene implementations but not all scenes have triggers; tamper indication has no siren. An independent ignition/key fallback remains a hardware requirement.

---

# Hardware

Current development platform

- ESP32 NodeMCU-32S
- 4-Channel Relay Module
- 12V Vehicle Electrical System

Current hardware configuration: active-low relay outputs on GPIO16/17/18/19/21, RGB data on GPIO22, vehicle inputs on GPIO34/35/32/33, and a Keyestudio MMA8452Q tilt sensor on I²C GPIO25/26 at address `0x1C` or `0x1D`.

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

**v2.3.0**

Working

- BLE
- Vehicle Controller
- Relay Manager
- Wi-Fi AP
- OTA stub (not functional)
- RGB Manager

Currently Improving

- Relay hardware integration
- BLE authentication
- Vehicle diagnostics
- Battery monitoring

---

# Roadmap

- Verify authenticated BLE pairing on actual phones
- Implement signed OTA and fault handling
- Diagnostic Trouble Codes
- CAN expansion
- Mobile App enhancements
- PCB controller design

---

# License

MIT License

---
