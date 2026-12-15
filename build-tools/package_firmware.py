from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parent.parent
ENVIRONMENT = "mk-signal-div-v2-1-stable"
BUILD_DIR = ROOT / ".pio" / "build" / ENVIRONMENT
PACKAGES_DIR = Path.home() / ".platformio" / "packages"
OUTPUT = ROOT / "dist" / "MK-SIGNAL-ESP32-S3-ILI9488-3.5inch-flash.bin"


def first_file(paths, description):
    for path in paths:
        if path.is_file():
            return path
    raise SystemExit(f"Required {description} was not produced by PlatformIO")


bootloader = first_file([BUILD_DIR / "bootloader.bin"], "bootloader image")
partitions = first_file([BUILD_DIR / "partitions.bin"], "partition table")
firmware = first_file([BUILD_DIR / "firmware.bin"], "application image")
esptool = first_file(
    sorted(PACKAGES_DIR.glob("tool-esptoolpy*/esptool.py")),
    "esptool merge utility",
)
boot_app0 = first_file(
    sorted(
        framework / "tools" / "partitions" / "boot_app0.bin"
        for framework in PACKAGES_DIR.glob("framework-arduinoespressif32*")
    ),
    "Arduino OTA initialization image",
)

OUTPUT.parent.mkdir(parents=True, exist_ok=True)
subprocess.run(
    [
        sys.executable,
        str(esptool),
        "--chip",
        "esp32s3",
        "merge_bin",
        "--flash_mode",
        "keep",
        "--flash_size",
        "keep",
        "--output",
        str(OUTPUT),
        "0x0",
        str(bootloader),
        "0x8000",
        str(partitions),
        "0xe000",
        str(boot_app0),
        "0x10000",
        str(firmware),
    ],
    check=True,
)
print(f"Created {OUTPUT}")
