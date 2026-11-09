# Pinout

## ESP32-C6 GPIO assignments

| Function | Pin | Description |
| :--- | :---: | :--- |
| Lock | GPIO18 | Active-low lock relay |
| Unlock | GPIO19 | Active-low unlock relay |
| Ignition | GPIO20 | Active-low ignition relay |
| Starter | GPIO21 | Active-low starter relay |
| Headlights | GPIO22 | Active-low headlights relay |
| RGB | GPIO23 | WS2812B single-wire data, GRB order, 120 pixels |

## Vehicle inputs

| Function | Pin | Notes |
| :--- | :---: | :--- |
| Battery sense | GPIO0 | ADC input. Must be conditioned to 0-3.3V maximum |
| Engine running | GPIO1 | Digital/pulse input through appropriate conditioning |
| Door trigger | GPIO2 | Digital input |
| Ignition input | GPIO3 | 12V ignition sense through optocoupler/conditioning |

## I2C sensors

| Signal | ESP32-C6 pin | Device |
| :--- | :---: | :--- |
| SDA | GPIO6 | MMA8452Q and ADS1115 |
| SCL | GPIO7 | MMA8452Q and ADS1115 |
| MMA8452Q address | `0x1C` or `0x1D` | Detected automatically |
| ADS1115 address | `0x48` | ADDR tied to ground |

## Temperature and oil sensors

| Input | ESP32 / ADS1115 | Sensor |
| :--- | :---: | :--- |
| Coolant reference | GPIO10 | Waterproof DS18B20, 12-bit OneWire |
| Intake coolant | ADS1115 A0 | 2-wire NTC sender |
| Water-pump coolant | ADS1115 A1 | 2-wire NTC sender; curve provisional until independently calibrated |
| Oil pressure | ADS1115 A2 | 5V, 0.5-4.5V sender; conditioned with 10kΩ/20kΩ divider |
| ADS1115 A3 | — | Reserved |

The battery voltage divider uses GPIO0. Its configured resistor ratio is
100kΩ (battery side) and 22kΩ (ground side); add automotive transient
protection and calibrate the reported voltage against a meter. The cabin
DS18B20 pin (GPIO11) remains reserved and is not currently read by firmware.

Relay outputs are active-low and initialize HIGH (inactive).

GPIO4, GPIO5, GPIO8, GPIO9 and GPIO15 are intentionally not used for vehicle control outputs because they have ESP32-C6 boot/strapping roles. GPIO12 and GPIO13 are also kept free for native USB Serial/JTAG use.

Power the WS2812B strip separately from the controller. Connect controller ground to strip power ground and use the 5V-powered 74AHCT125 level buffer between the 3.3V ESP32-C6 RGB data output and strip DIN.
