# Validation — safety hardening candidate

Checked on 16 December 2026. Changes are local on `fix/safety-command-auth`. No truck firmware was flashed and no hardware actuation was performed.

| Check | Result |
| --- | --- |
| NodeMCU-32S release compilation/link/image generation | PASS |
| Native tests of actual RelayManager.cpp | PASS: preload ordering, lock/unlock exclusion, ignition-off cancellation, crank timeout, millis rollover |
| Companion signing and telemetry smoke checks | PASS with exact crypto 3.0.7 and independent Python HMAC test vector |
| Companion Dart static analysis | PASS: no issues, Flutter 3.44 source/engine metadata with pinned app package versions |
| Dart formatting / git whitespace checks | PASS |
| Full Flutter widget test execution | NOT RUN: Flutter runner could not bootstrap missing tool dependencies; confirmation/rejection regression tests are included but unexecuted |
| BLE pairing, encrypted writes, MTU, acknowledgements, HTTP replay rejection on ESP32 | NOT PHYSICALLY TESTED |
| Crank interlocks, running feedback, boot/reset output waveform, ignition brownout fallback | NOT PHYSICALLY TESTED; remote start disabled by default |

The firmware was built with PlatformIO 6.2.0, espressif32 platform 6.12.0, Arduino ESP32 core 2.0.17, FastLED 3.6.0, NimBLE-Arduino 2.5.1, ArduinoJson 7.4.2. A temporary config used the same pinned dependencies from local upstream checkouts because the package registry repeatedly stalled. The repository platformio.ini retains the standard registry declarations with these exact versions. Firmware RAM: 55,980 / 327,680 bytes; flash: 1,114,269 / 1,310,720 bytes.

The first build also exposed a pre-existing RGB header case mismatch (`config.h` versus `Config.h`) and an undefined brightness name; both were corrected. FastLED is pinned to the original 3.6.0 baseline because the resolved 3.10.10 failed inside its own source.

These checks establish compilation and the listed local behavior only. They do not certify the vehicle installation. Read SECURITY.md for the provisioning process, protocol, deliberate safety gates and outstanding hardware work. The currently installed controller remains unchanged.
