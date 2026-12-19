# DS18B20 cabin temperature (2.4.0-rc3)

Surplustronics MOD0380: red to 3V3, black to GND, yellow to GPIO23; 4.7 kOhm pull-up from GPIO23 to 3V3. Connect with power off. Use three-wire external power; parasite-powered probes are rejected. One probe on this bus for commissioning.

The driver requests a conversion and returns immediately. It waits at least 800 ms between loop calls before reading the scratchpad. Bus operations are skipped whenever OTA or a timed lock, unlock, starter or horn output is active. Presence, ROM/scratchpad CRC, configuration and measurement-range checks reject invalid readings. Values expire after 3 seconds; a missing probe is rescanned every 2 seconds. Exactly 85 C is suppressed as the DS18B20 power-on sentinel for this cabin channel; this channel is not an engine-overheat measurement.

Both Bluetooth and HTTP expose cabinTemperature plus cabinTemperatureValid. Invalid readings are JSON null with validity false. App 1.3.3 adds Cabin Temp in the unused portrait gauge position and the landscape gauge picker. Coolant and oil channels remain unimplemented/unavailable.

Use the application-only OTA.bin through the app after enabling the physical USB bench update window with loads disconnected. OTA does not rewrite the partition table, bootloader, NVS credentials or saved tilt calibration. No USB flashing is requested for this update. Verify room temperature, warm the probe by hand, then unplug it and check N/A before commissioning further sensors.
