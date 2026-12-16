# Changelog

## Unreleased safety hardening candidate
- See SECURITY.md for implemented authentication, protocol 2, relay and interlock gates, limitations and validation.
- Removed fabricated live battery/coolant readings and shared WiFi password.
- Corrected earlier feature claims below: battery acquisition, runtime tracking, fault logging and OTA progress were not implemented in 2.3.0.

## Release 2.3.0 (historical scaffold; claims corrected)
- Repository cleanup and reorganization
- Serial logging replaced with centralized Logger system
- Headers moved to include directory
- Firmware renamed from Project Genesis to L200 Nexus ACP Automotive Control Platform
- Added secure BLE pairing placeholder
- Added encrypted command channel placeholder
- Battery monitoring placeholder only
- Diagnostic data scaffolding only
- Engine runtime tracking not implemented
- Fault logging placeholder only
- OTA progress placeholder only
- Prepared for future CAN support

## Outstanding work
- Hardware ignition fallback and independently bounded starter driver.
- Verify neutral/clutch inputs and GPIO34 signal conditioning before enabling remote start.
- Calibrated telemetry, response authentication, challenge expiry, key rotation UI, physical bench validation, OTA and fault handling.

## Release 2.1.0-a3 (Foundation Release)
- Architecture Freeze: L200 NEXUS ACP Version 2.1.
- Core Modular Framework implemented.
- All primary system managers added as compilable shell classes:
  - BLEManager, WiFiManager, SensorManager, FaultManager, OTAManager, SecurityManager.
- Formal Architecture documentation created in /docs.
- Relay mapping and RGB scene language frozen.

## Release 2.1.0-a2
- Vehicle core architecture implemented.
- VehicleState, RelayManager, and VehicleManager added.

## Release 2.1.0-a1
- Project restarted using PlatformIO.
- Initial system framework implemented.
- Logger and System Manager added.
