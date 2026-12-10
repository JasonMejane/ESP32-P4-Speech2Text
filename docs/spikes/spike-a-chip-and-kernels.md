# Spike A: chip revision and PIE kernels on the M5Stamp P4

The goal is to find out whether esp32-pie-asr's PIE kernels give correct results on our board's chip. The answer feeds the go/no-go decision in [ADR 0002](../adr/0002-port-pie-asr-to-p4-v1-on-m5stamp.md).

You need the M5Stamp P4 on its USB-C port (USB-Serial-JTAG, usually `/dev/ttyACM0`) and ESP-IDF v6.1 installed. No SD card, mic or wiring.

## 0. Install ESP-IDF v6.1 (once)

On CachyOS / Arch:

```bash
sudo pacman -S --needed git gcc make flex bison gperf python cmake ninja ccache dfu-util libusb
sudo usermod -aG uucp $USER          # serial access; log out and back in
```

On Fedora / Nobara:

```bash
sudo dnf install git wget flex bison gperf python3 cmake ninja-build ccache dfu-util libusb1
sudo usermod -aG dialout $USER       # serial access; log out and back in
```

Then on either:

```bash
mkdir -p ~/esp && cd ~/esp
git clone -b v6.1 --recursive --shallow-submodules --depth 1 https://github.com/espressif/esp-idf.git esp-idf-v6.1
cd esp-idf-v6.1 && ./install.sh esp32p4
```

In each new shell, run `source ~/esp/esp-idf-v6.1/export.sh` (an alias in your shell profile helps). To check the install, run `idf.py --version`; it should print `v6.1`. After plugging the board in, `ls /dev/ttyACM*` should list a port.

If `install.sh` fails while creating the Python environment, the system Python may be newer than IDF 6.1 supports (unverified). Install Python 3.12 (`uv python install 3.12` or AUR `python312`), put it first in `PATH`, and rerun `install.sh`.

## 1. Read the chip

```bash
source ~/esp/esp-idf-v6.1/export.sh
esptool --chip esp32p4 -p /dev/ttyACM0 chip-id     # look for "Chip is ESP32-P4 (revision vX.Y)"
esptool --chip esp32p4 -p /dev/ttyACM0 flash-id    # look for "Detected flash size: 16MB"
```

Older esptool spells these `esptool.py ... chip_id` and `flash_id`.

- **v3.x**: the v3 build applies. Skip step 3 and build with the repo's own `sdkconfig.defaults`.
- **v1.x**: apply the v1 overrides in step 3.

## 2. Get esp32-pie-asr at a pinned commit

Clone it into a scratch directory outside this repo:

```bash
mkdir -p ~/spikes && cd ~/spikes
git clone https://github.com/BoumedineBillal/esp32-pie-asr.git
cd esp32-pie-asr && git checkout 68fcf8152f1ae33d60168dcefc464c58bd0366fe
cd pieasr/tests/target
```

## 3. v1 overrides (v1.x chip only)

Create `sdkconfig.v1` next to `sdkconfig.defaults`:

```
CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y
# CONFIG_SPIRAM_SPEED_250M is not set
CONFIG_SPIRAM_SPEED_200M=y
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_360=y
```

## 4. Build, then check the effective config

```bash
rm -f sdkconfig
idf.py -D IDF_TARGET=esp32p4 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.v1" build   # v3: drop the ;sdkconfig.v1
grep -E "REV_LESS_V3|SPIRAM_SPEED_|CPU_FREQ_MHZ=|L2_CACHE_(256KB|LINE_128B)" sdkconfig
```

Expected on v1: `REV_LESS_V3=y`, `SPIRAM_SPEED_200M=y`, `CPU_FREQ_MHZ=360`, and both L2 cache options `=y`. If menuconfig dropped an option, write it down: that's a finding.

## 5. Flash and capture

```bash
mkdir -p logs
idf.py -p /dev/ttyACM0 flash monitor | tee logs/run.txt     # wait for "kernels done", then Ctrl+]
```

Then check the log:

```bash
grep -aE "chip revision|cpu freq|PSRAM|wrong|cycles|kernels" logs/run.txt | tr -d '\r'
grep -aoE "[0-9]+ wrong" logs/run.txt | grep -vc "^0 wrong"     # must print 0
```

## Pass criteria

- `kernels done` appears in the log.
- Every `<n> wrong` count is 0.
- The boot log shows 32 MB of PSRAM.

A failure means some kernel prints a non-zero `wrong` count. Write down which kernels failed. If they're the round-to-nearest ones (elementwise, depthwise, output), the cause is probably the rounding difference identified in ADR 0002.

## Record (in `spike-a-results.md`)

- Chip revision, flash size, PSRAM size, CPU frequency, all as read from the boot log.
- The effective `sdkconfig` lines from step 4.
- Every `wrong` line and every cycle-count line, verbatim.
- Verdict: pass or fail. If it fails, list the failing kernels.
