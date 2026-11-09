# L200 Nexus ESP32-C6 wiring

## I2C bus: MMA8452Q and ADS1115

Both devices share the configured I2C bus:

| Signal | ESP32-C6 | Device |
|---|---:|---|
| SDA | GPIO6 | MMA8452Q and ADS1115 |
| SCL | GPIO7 | MMA8452Q and ADS1115 |
| 3.3V | 3.3V | Both devices |
| GND | GND | Common ground |

The MMA8452Q is detected at address `0x1C` or `0x1D`. Its INT pins are unused.
The ADS1115 ADDR pin is grounded for address `0x48`; ALRT is unused. The ADC
uses the ±4.096V PGA setting, but its analog inputs must remain between ground
and its 3.3V supply.

## NTC coolant senders

Wire each 2-wire sender as its own divider:

```text
3.3V -> 10kΩ, 1% pull-up -> sensor junction
sensor junction -> NTC sender wire 1
NTC sender wire 2 -> sensor ground
sensor junction -> 1kΩ series resistor -> ADS1115 A0 (intake) or A1 (pump)
100nF capacitor from the ADS1115 input side of the series resistor to ground
```

The firmware uses the measured table for the intake sender. The water-pump
sender uses the same curve as a **provisional** estimate until that sender is
calibrated independently. Neither channel extrapolates outside 21–97°C; open,
short, and out-of-range readings are invalid and displayed as `N/A`.

| Temperature (°C) | Measured resistance (Ω) |
|---:|---:|
| 21 | 65400 |
| 35 | 37000 |
| 45 | 22500 |
| 50 | 18030 |
| 55 | 14980 |
| 61 | 11510 |
| 65 | 10120 |
| 80 | 5480 |
| 84 | 4830 |
| 97 | 3340 |

## Oil pressure

For the 5V, 0.5–4.5V sender, connect its signal through a 10kΩ upper resistor
to ADS1115 A2 and a 20kΩ lower resistor from A2 to ground. This scales the
sender's maximum 4.5V output to 3.0V. Confirm the sender's full-scale PSI
matches the 150 PSI configured in firmware. Add suitable automotive transient
protection before vehicle use. ADS1115 A3 is reserved.

## Battery voltage

The firmware measures the battery through ESP32-C6 ADC GPIO0 using a 100kΩ
upper resistor from battery positive and a 22kΩ lower resistor from the
divider junction to ground. Put a 1kΩ series resistor between the divider
junction and GPIO0, and a 100nF capacitor from GPIO0 to ground. This ratio
scales 16V to about 2.9V. Join grounds, fuse the vehicle-side feed, and install
appropriate automotive transient protection. **Never connect vehicle battery
voltage directly to an ESP32 pin.** Verify and calibrate the displayed reading
against a multimeter after wiring.

## Coolant reference probe

Connect the waterproof 3-wire DS18B20 to GPIO10, 3.3V, and ground. Add a 4.7kΩ
pull-up from its data line to 3.3V. Firmware requests 12-bit conversions and
displays the reading as a separate coolant-reference gauge. GPIO11 remains
reserved for a possible future cabin probe.

## Existing vehicle and RGB wiring

Follow [PINOUT.md](./PINOUT.md) for the full C6 GPIO map. Relay inputs are
active-low and initialize inactive. The 120-pixel WS2812B strip is powered
separately. Use the 5V-powered 74AHCT125 level buffer between GPIO23 and
the strip's data input. Tie the buffer, strip-supply, and ESP32 grounds
together. Never connect strip supply voltage to an ESP32 GPIO.

Automotive battery and sender lines can have damaging transients. Provide
appropriate fusing, transient suppression, and signal conditioning before
connecting the vehicle.
