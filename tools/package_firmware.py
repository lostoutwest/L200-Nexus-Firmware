"""Package separate USB flash images and an application-only OTA image; never erase NVS."""
from pathlib import Path
import hashlib
import json
import os
import struct
import subprocess
import zipfile

root = Path(__file__).resolve().parents[1]
build = root / '.pio/build/nodemcu32s'
framework = Path.home() / '.platformio/packages/framework-arduinoespressif32'
output = root / 'dist'
output.mkdir(exist_ok=True)
version = '2.4.0-rc4'
name = f'L200-Nexus-NodeMCU-{version}'
app = (build / 'firmware.bin').read_bytes()
assert app[0] == 0xE9 and struct.unpack_from('<H', app, 12)[0] == 0, 'Wrong ESP32 image target'
assert len(app) <= 0x140000, 'Image exceeds the 1.25 MiB application slot'
files = {
    'firmware.bin': app,
    'bootloader.bin': (build / 'bootloader.bin').read_bytes(),
    'partitions.bin': (build / 'partitions.bin').read_bytes(),
    'boot_app0.bin': (framework / 'tools/partitions/boot_app0.bin').read_bytes(),
}
commit = os.environ.get('GITHUB_SHA') or subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip()
manifest = {
    'version': version, 'board': 'NodeMCU-32S', 'chip': 'classic ESP32',
    'source_repository': 'lostoutwest/L200-Nexus-Firmware', 'source_commit': commit,
    'protocol': 2, 'flash_bytes': 4194304, 'app_slot_bytes': 0x140000,
    'ota': True, 'horn_pin': -1, 'alarm_enabled': False,
    'cabin_probe': {'model': 'DS18B20', 'gpio': 23, 'power_v': 3.3, 'pullup_ohms': 4700},
    'oil_pressure': {'adc': 'ADS1115', 'address': '0x48', 'channel': 'A2', 'range_psi': 150, 'divider': [10000, 15000]},
    'engine_signal_verified': False, 'remote_start_enabled': False,
    'toolchain': subprocess.check_output(['pio', '--version'], text=True).strip(),
    'images': {file: {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()} for file, data in files.items()},
    'usb_offsets': {'bootloader.bin': '0x1000', 'partitions.bin': '0x8000', 'boot_app0.bin': '0xe000', 'firmware.bin': '0x10000'},
}
files['manifest.json'] = (json.dumps(manifest, indent=2) + '\n').encode()
files['SHA256SUMS.txt'] = ''.join(f'{hashlib.sha256(data).hexdigest()}  {file}\n' for file, data in files.items()).encode()
files['USB-INSTALL.txt'] = f'''L200 NEXUS {version} — NodeMCU-32S classic ESP32 ONLY
Source: https://github.com/lostoutwest/L200-Nexus-Firmware/commit/{commit}

This is a bench-test candidate, not a confirmation of the truck's wiring.
Do not use on ATEA / ESP32-C6. No board has been flashed by this packaging job.

INCLUDED
- firmware.bin: application image for first USB installation or later OTA.
- bootloader.bin, partitions.bin, boot_app0.bin: first-install USB support images.
- manifest.json and SHA256SUMS.txt: board, source revision, offsets and hashes.

BEFORE USB INSTALLATION
Power the controller by USB with vehicle load supplies disconnected. Verify the
actual chip, GPIO wiring, flash size (4 MB) and existing partition table. Keep a
backup of the currently working firmware/settings before changing the board.
This source uses the standard Arduino ESP32 two-slot table (partitions.csv).
If the existing board layout differs, reconcile/back up settings before flashing.

USB INSTALLATION
Install Python/esptool on the computer connected to the board. From this folder,
replace COM_PORT with the detected serial port and enter download mode if needed:

python -m esptool --chip esp32 --port COM_PORT --baud 460800 write_flash -z --flash_mode dio --flash_freq 40m --flash_size 4MB 0x1000 bootloader.bin 0x8000 partitions.bin 0xe000 boot_app0.bin 0x10000 firmware.bin

Use separate images at these exact offsets. Do not use erase_flash/erase-all or a
merged whole-flash image: those can destroy NVS device credentials. This command
leaves the standard NVS area 0x9000..0xdfff untouched. It resets OTA selection to
app0. Existing nonstandard layouts cannot be assumed safe from this description.

AFTER FIRST USB INSTALLATION
Verify firmware version and outputs on the bench, then pair/provision the app.
Wi-Fi password, BLE passkey and command key are per-device NVS settings. Normal
OTA writes only the inactive app slot and does not erase these settings.

LATER OTA
Connect the phone to L200-NEXUS Wi-Fi and use only firmware.bin in the app's
firmware screen. Never upload bootloader.bin, partitions.bin or boot_app0.bin.
Until engine feedback is actually wired and verified, enable the physical USB
bench window (loads disconnected) via serial at 115200 baud:
ENABLE_OTA_BENCH_LOADS_DISCONNECTED
The window lasts five minutes. The upload has its own two-minute deadline.

CURRENT GATES
Horn is unassigned; all alarm arming, engine-feedback validity and remote starting
remain disabled. Do not enable them just to make a feature button or OTA available.
Door triggering is not connected/implemented. Unsupported battery/coolant channels
are reported unavailable, not simulated. Reconcile the actually installed/local
sensor implementation before replacing a working custom firmware build.

This firmware supplies authenticated Bluetooth commands and Wi-Fi OTA. Widget
appearance and phone background reconnection live in the matching APK. This does
not add cellular internet. Real Bluetooth, wiring, sensor and power-loss testing
remain outstanding. Boot-health automatic rollback is not enabled; keep USB recovery.
'''.encode()
(output / f'{name}-OTA.bin').write_bytes(app)
with zipfile.ZipFile(output / f'{name}-USB-kit.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
    for file, data in files.items():
        archive.writestr(f'{name}/{file}', data)
print(json.dumps(manifest, indent=2))
