# ESP32-C6 NEXUS Pin Map

This map matches the current `l200-nexus-c6` PlatformIO environment and
`include/Config.h`.

| Function | GPIO |
| --- | ---: |
| Battery ADC | 0 |
| Engine-running input | 1 |
| Door trigger input | 2 |
| Ignition input | 3 |
| MMA8452Q and ADS1115 SDA | 6 |
| MMA8452Q and ADS1115 SCL | 7 |
| Coolant-reference DS18B20 | 10 |
| Future cabin DS18B20 (unused) | 11 |
| Lock relay | 18 |
| Unlock relay | 19 |
| Ignition relay | 20 |
| Starter relay | 21 |
| Headlight relay | 22 |
| WS2812B RGB data | 23 |

The ADS1115 is at `0x48`: A0 intake NTC, A1 water-pump NTC, A2 conditioned
oil pressure, and A3 reserved. The MMA8452Q uses address `0x1C` or `0x1D`.
Use a 4.7kΩ pull-up from the DS18B20 data line to 3.3V.

Battery GPIO0 uses a 100kΩ upper / 22kΩ lower divider with a 1kΩ series
resistor and 100nF ADC filter. The oil sender's 0.5–4.5V output is scaled
through 10kΩ upper / 20kΩ lower resistors before ADS1115 A2. These dividers
are not substitutes for automotive transient protection. Never connect 5V or
12V directly to an ESP32-C6 GPIO or ADS1115 input.
