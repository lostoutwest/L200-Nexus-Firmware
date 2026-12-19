# L200 OTA update candidate

This is a draft for the NodeMCU-32S classic ESP32, not ATEA's ESP32-C6. No controller has been flashed with this candidate. Companion app: `lostoutwest/L200-Nexus-App`, branch `feature/horn-widgets-ota`.

## First installation

Build and USB-flash this firmware and its partition table once. Confirm the actual board is NodeMCU-32S and the loom matches PINOUT.md before flashing. The explicit 4MB partition table preserves Arduino ESP32's default offsets: app0 0x10000, app1 0x150000, each 0x140000 bytes. If the installed partition table differs, install the correct table by USB; OTA cannot change it. Back up provisioned settings before an initial flash. Normal application OTA does not erase NVS.

The horn relay is unassigned (`PIN_HORN_RELAY=-1`), alarm arming is disabled (`ALARM_ENABLED=0`), engine feedback remains unverified and remote starting remains disabled. Do not enable any of these merely to make OTA available. Door input is not connected or used as an alarm trigger.

## Current update procedure

Until real engine feedback is connected and verified, only a temporary physical bench window can enable OTA:

1. Disconnect vehicle load supplies and power the controller by USB. This is an operator declaration; firmware cannot detect disconnected loads.
2. Through the USB serial terminal at 115200 baud, send `ENABLE_OTA_BENCH_LOADS_DISCONNECTED` followed by a newline. This enables a five-minute window and sets all relay outputs inactive.
3. Connect the Android phone to the controller's password-protected `L200-NEXUS` Wi-Fi. Enter the provisioned command key in Connection if necessary; it stays in app memory.
4. Open Firmware update from the control dashboard's update icon. Refresh controller status, select this board's application `firmware.bin`, then upload. Do not upload bootloader.bin, partitions.bin, a merged flash image or ATEA firmware.
5. Keep power, Wi-Fi and the app active until the controller confirms activation. It restarts after returning the successful response. Reconnect and refresh to confirm the running firmware version.

When engine feedback has been physically verified, an installer may enable ENGINE_SIGNAL_VERIFIED after testing its conditioning, polarity and running/stopped behavior. The OTA interlock then reads the real engine input, also requiring ignition off and no starter/door pulse. This is separate from enabling remote start or the alarm. No wireless update is allowed while engine feedback reports running.

## Protocol and failure handling

GET `/api/status` adds firmware, ota_supported, ota_ready, ota_busy, ota_target (`nodemcu32s`) and ota_max_size.

POST `/api/ota/authorize` accepts `{nonce,target,size,sha256,mac}`. The existing device key signs the exact UTF-8 payload `L200-OTA-V1\n<nonce>\nnodemcu32s\n<size decimal>\n<lowercase SHA-256>`. A successful MAC consumes the shared command nonce. The server returns a random one-use ticket. No device key is transmitted.

POST `/api/ota/upload` sends one multipart firmware file and header `X-L200-OTA-Token`. Authorization and upload share a two-minute lifetime. Target ESP32 chip ID, size, SHA-256, flash writes and the ESP32 image validation must pass before Update.end selects the inactive slot. The ticket cannot restart an upload. Additional files, truncation, digest mismatch and interrupted uploads invalidate the transaction. Actuator commands are rejected while OTA is authorized, receiving, verified or rebooting. All relay outputs are inactive before any flash writing.

The client never retries an upload automatically. If the completion response is lost, reconnect and inspect the running version before retrying. Incomplete uploads do not select a new boot slot. A fully activated image that boots but malfunctions is a different failure: this build does **not** enable bootloader automatic health rollback. USB recovery remains necessary. OTA cannot repair a corrupted partition table or bootloader.

The device key authorizes an owner-supplied image; this is not manufacturer-signed release verification or Secure Boot. Updates travel over the local WPA-protected AP using the existing HTTP transport, not an internet update service or TLS endpoint.

## Candidate validation (18 December 2026)

- PASS: NodeMCU-32S release compile, link and firmware image generation with the explicit two-slot partition table. Same pinned firmware library versions as platformio.ini were used from local upstream checkouts because the normal registry was unavailable.
- PASS: native RelayManager tests with horn unassigned and with a test GPIO, including bounded/repeated horn pulses, safeOff cancellation and inactive levels.
- PASS: native alarm-policy tests for settling, fresh samples, sloped parking, tow/impact, bounded cycle, no automatic re-trigger and timer rollover.
- PASS: companion standalone Dart upload/authentication checks and targeted Dart analysis.
- NOT TESTED: physical flash, interrupted upload on real hardware, output voltages during flash/reset, Wi-Fi reconnect, firmware activation on the actual device, Kotlin/Android build and phone widget behavior.

This candidate is not yet a validated vehicle installation. No automatic health rollback is claimed.
