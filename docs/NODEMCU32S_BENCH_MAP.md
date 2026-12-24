# L200 Nexus: NodeMCU-32S wiring and bench checks

Target: classic ESP32 NodeMCU-32S, local build based on c6140177 with the WS2812B change. Not the ESP32-C6. GPIO numbers, not header positions.

| Circuit | Pin | Status in flashed firmware |
| --- | --- | --- |
| Lock / unlock | GPIO16 / GPIO17 | Active-high 250 ms pulses (LOW idle, HIGH pulse, LOW off); initialized inactive. |
| Ignition / starter | GPIO18 / GPIO19 | Active-low relay outputs; ignition status is commanded state, not physical feedback. Remote start disabled; keep both vehicle loads disconnected. |
| Headlights | GPIO21 | Active-low relay command; not RGB data. |
| WS2812B RGB | GPIO22 | GRB, 120 configured pixels; independent regulated 5 V strip supply, common ground, AHCT level shifter into strip DIN. |
| MMA8452Q | SDA GPIO25, SCL GPIO26 | 3.3 V I2C, 0x1C/0x1D. Tilt, motion, and tamper code present; wiring not tested. GPIO27/GPIO13 are interrupt reservations, not read. |
| Engine running | GPIO34 | Pin reserved; input read compiled out (ENGINE_SIGNAL_VERIFIED=0). Requires conditioned and externally biased 3.3 V logic. Never connect to coil negative directly. |
| Battery | GPIO35 | Reserved on ADC1. No telemetry yet. The chosen 150k over 20k divider gives an 8.5x multiplier (14.4 V -> about 1.69 V nominal). Divider alone does not protect against vehicle transients; validate calibration, filter, and protection first. |
| Door trigger | GPIO32 | Reserved; polarity and interface not verified; no read in firmware. |
| Key ignition sense | GPIO33 | Reserved; use protected interface, not raw vehicle voltage; no read in firmware. |
| ADS1115 | Proposed: share GPIO25/26, ADDR to GND (0x48), 3.3 V bus pull-ups | A2 oil pressure driver implemented in 2.4.0-rc4 (see OIL_PRESSURE.md); A0 intake coolant sender and A1 water-pump sender are still planned; A3 spare. The two resistive senders each need their own measured bias/reference and open/short detection. Oil sender needs regulated 5 V and its 0.5-4.5 V output must be scaled below the 3.3 V ADC supply. |
| DS18B20 cabin temperature | GPIO23 DQ, 4.7k pull-up to 3.3 V | Three-wire power: red 3V3, black GND, yellow GPIO23 for Surplustronics MOD0380. Async conversions; presence/CRC/range/power-on-sentinel checks. Missing, invalid or stale samples are unavailable. Measurement range is -55..125 C; exactly 85 C is suppressed as a power-on sentinel for this cabin channel. |
| AFR, MAP, EGT | Unassigned | Do not wire by guess. Identify the exact sensors/conditioners before choosing wiring. |
| Neutral and clutch interlocks | Unassigned | No software or hardware authorization to enable remote start. |

Use GPIO numbers on the board; do not copy the C6 wiring (GPIO6/7 are reserved for flash on this classic ESP32). Keep the UART pins free for programming. GPIO34/35 are input-only with no internal pull resistors. Never put raw 12 V or coil voltage on a GPIO. Keep sensor and logic grounds referenced correctly and use automotive protection before connecting the vehicle.

## Bench pass criteria
1. USB only, all vehicle wires/relay loads off. Get the boot log at 115200 with no credential commands. Expect System Ready; if attached, MMA8452Q ready at 0x1C or 0x1D.
2. With the regulated 5 V strip supply wired correctly, expect warm idle light. Verify count and orientation. With the tilt board fitted, verify pitch/roll responds when tilted and motion/tamper responds while locked.
3. Use unloaded logic measurements: relay lines should start inactive; lock/unlock should produce separate 250 ms active-high pulses, and headlight output must not affect RGB data. Do not energize ignition/starter circuits on the bench or enable remote start.
4. Once telemetry code and protected circuits are in place, compare battery readings against a meter and each coolant channel against its own known resistance/reference. Unplug each sensor individually and verify invalid readings, not zero. Check the oil sender against its datasheet/reference pressure and the DS18B20 against a known thermometer.

