# Safety hardening candidate — protocol 2

This branch is a development candidate, not a verified vehicle installation. Do not flash with starter, ignition or other vehicle loads connected. These changes are for the NodeMCU-32S firmware in this repository. The app also has an ESP32-C6/ADS1115 controller profile; that is a different target and its pins must not be copied here.

## Controls and provisioning

- BLE command writes require encryption, MITM authentication and bonding, with LE Secure Connections enabled. Plaintext legacy commands and write-without-response are removed. Pair using the device-specific six-digit passkey.
- The device generates a random 32-byte command key, 32-character WiFi password and BLE passkey, stored in the `l200-security` NVS namespace. No universal password or command key is built in. Failure to open/write NVS prevents networking from starting.
- Over physically trusted USB serial at 115200 baud, send `SHOW_DEVICE_CREDENTIALS` followed by a newline to retrieve credentials. Protect the output. Do not post it in issues, logs or public files. The app accepts the command key in Connection and holds it in memory for that session only. Use Android WiFi settings for the per-device AP password and the OS pairing prompt for the BLE passkey.
- For a compromised device, isolate vehicle loads, erase its NVS and reflash/reprovision locally; remove old phone bonds and re-pair. NVS erase also removes other persisted settings. This candidate does not implement remote key rotation, encrypted flash storage or an installation UI.

## Command contract

GET `/api/status` and BLE status reads return `protocol: 2` and a 32-character lowercase hexadecimal `nonce`. Read a fresh challenge before each command. BLE clients negotiate MTU 517 and subscribe to status notifications before writing.

Send JSON with `command`, `nonce` and `mac` (64 lowercase hex characters). `mac` is HMAC-SHA256 with the raw 32-byte device key, over UTF-8:

```
L200-CMD-V2\n<nonce>\n<command>
```

The line separators above are actual LF bytes; no trailing newline. The same verifier serves BLE and HTTP. A valid MAC consumes the random challenge before command execution, including safety rejections. Replayed, stale, modified, unsigned and malformed requests fail. Fetch another status after a failed request. Never retry a timed-out actuator command automatically: the result may be unknown.

Supported commands: LOCK, UNLOCK, IGNITION_ON, IGNITION_OFF, START_ENGINE, STOP_ENGINE, HEADLIGHT_ON, HEADLIGHT_OFF. Unsupported RGB and CALIBRATE_TILT requests fail; enumerated scenes do not imply wired triggers. STATUS is a characteristic read or HTTP GET, not an actuator write.

HTTP returns 401 for invalid authentication, 409 for an unsupported/interlocked command, 200 plus current status for accepted commands. BLE acknowledgement includes `request_nonce`, `command` and `ok`; a write acknowledgement alone does not mean actuation succeeded. A full queue or dropped packet produces a client timeout. BLE callbacks copy packets into a bounded queue; the main loop alone validates, dispatches and updates vehicle state. Periodic status uses BLE_NOTIFY_MS.

WiFi is WPA-protected, with signed HTTP commands; HTTP telemetry is not independently authenticated or confidential. App cleartext allowance is restricted to 192.168.4.1. HMAC authenticates commands, not server responses. Do not use response telemetry as a hardware safety interlock. The challenge has no time-based expiry; it remains usable once until replaced or reboot. A captured valid pending command can be delayed. Secure transport/response authentication and short-lived challenges remain future work.

## Engine and wiring gates

Remote START_ENGINE is rejected by default. Enabling it requires deliberate installer configuration of REMOTE_START_ENABLED, ENGINE_SIGNAL_VERIFIED, PIN_NEUTRAL_SAFE and PIN_CLUTCH_SAFE, with verified external wiring and open-circuit-safe polarity. Both configured interlocks must indicate safe. A UI parked confirmation is not a safety input. No GPIO has been assigned to these unverified switches.

GPIO34 is input-only, lacks internal pull resistors and must have external bias and automotive signal conditioning. ENGINE_SIGNAL_VERIFIED defaults to 0; engine_valid stays false until the input type/polarity is confirmed. With that flag enabled, state comes from GPIO34, and a running signal cancels cranking. A coil-negative RPM pulse train cannot be treated as a steady digital running signal; condition it appropriately or implement pulse acquisition before enabling. Input debounce and plausibility monitoring still need hardware-specific implementation.

Crank pulses stop at STARTER_TIME (800 ms), ignition-off cancels an active crank, a running/safe-input transition cancels cranking, and ENGINE_RETRY_DELAY blocks rapid retries. No automatic retries. This is a software deadline serviced by loop(), not an independent hardware timeout. A stalled CPU can still hold a relay: a hardware starter timer/interlock is required for that failure case. Lock and unlock pulses exclude each other; status changes only when a pulse was accepted. Lock status represents the commanded pulse, not physical door-position feedback.

Outputs are written HIGH before pinMode(OUTPUT), at the first setup action. Hardware pull-ups and a suitable driver are still required during reset/ROM boot before setup executes. Preloading does not guarantee glitch-free power-up hardware.

Ignition is still held by an ESP32 output. Reset, brownout and power loss can drop it. Retain the original key-operated ignition/start path and design an electrically isolated, independently maintained ignition circuit with an automotive electrician. Do not use this controller as the sole ignition supply for road driving. No hardware bypass/latch has been installed or verified by this patch. STOP/IGNITION_OFF still cut controller ignition; no speed-based stop interlock is claimed.

Battery and coolant are null with explicit false validity flags; no calibrated live acquisition exists here. OTA and fault logging remain stubs. Tamper is a visual RGB indication with no siren output. Unlock/leaving locked mode restores IDLE. Scene effects and real sensor calibration remain incomplete.

## Validation

Native relay regression: compile `test/native/relay_test.cpp` together with `src/RelayManager.cpp` using `-I test/native`, then run the result. It verifies output preload ordering, pulse exclusion, cancel-on-ignition-off, timeout and millis rollover.

Before installation: build the exact board; verify unsigned/wrong-key/replay rejection over both transports, bonding/passkey behavior, BLE acknowledgement and MTU negotiation, app error display, persistence across reboot and NVS failure. With all loads isolated use a scope to verify boot/reset output levels. Bench-test switch open/short/unsafe transitions, crank deadlines, failed starts and running detection. Test ignition brownout behavior with the independent circuit before any road use. These physical checks have not been performed.
