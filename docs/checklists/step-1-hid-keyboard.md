# Board checklist, step 1: the HID keyboard types a fixed string

Firmware: `firmware/`, with no Model, mic, button or LED yet. All checks passed on the board on 2026-11-22.

## Wiring (USB unplugged)

| Keyboard USB-C breakout | Stamp |
|---|---|
| D+ (A6/B6) | G27 |
| D− (A7/B7) | G26 |
| GND | GND |
| CC1, CC2 | not needed with a USB-A cable |
| VBUS | not connected for this step |

The board runs from its own USB-C. Leaving VBUS off avoids two supplies on the 5V rail, so the diode isn't needed yet; VBUS comes in the last part below. Before plugging anything in, check that the breakout's VBUS isn't touching anything, that there's no short between D+, D− and GND, and none between 3.3V and GND.

## Run

```bash
source ~/esp/esp-idf-v6.1/export.sh && cd firmware && idf.py -p /dev/ttyACM0 flash monitor
```

1. Plug the board's own USB-C, flash, open the monitor.
2. Plug the keyboard's USB-A cable (a data cable, not charge-only) into the Host. The log shows `Host keyboard: ready`.
3. Put an empty text editor in focus, press `t` in the monitor, then go back to the editor within 5 s.

## Check

| Check | Pass | Result |
|---|---|---|
| Host sees the keyboard | `lsusb` shows `303a:4004`; the log says `ready` | Pass: `303a:4004 Speech2Text Keyboard` |
| Text | identical to `TEST_TEXT` in `app_main.cpp` (the `’` becomes `'`) | Pass: identical, Host on KDE Wayland with `ca(multix)` |
| CapsLock on | the log says `CapsLock on`; `t` gives the same text, letters and accents in the right case, digits still digits | Pass: identical text; log followed the CapsLock state |
| Speed | the log's `typed in N ms`, about 11–13 ms per character | Pass: 2080 ms for 208 characters, 10 ms each |
| Unplug the keyboard while typing | the log says `stopped: the Host is gone`, no crash | Pass: stopped after 961 ms, no crash (see note) |
| Plug it back | `ready` again, `t` works | Pass: `ready`, then typed in 2080 ms |

The `t` command and `TEST_TEXT` were removed after this step, when the dictation firmware replaced them.

About the unplug check: without VBUS the board can't see the cable being pulled. Typing stops at once because the Host stops polling, but `Host keyboard: not ready` is only logged at the next plug-in (bus reset). Once the board is powered from the keyboard cable, unplugging turns it off, so this doesn't matter.

## Then: powered by the keyboard cable

Do this after the checks above. Unplug both cables, then wire VBUS → diode anode, cathode (the stripe) → Stamp 5V pad. Keep the board's own USB-C unplugged: powering from both at once is untested ([step 2](step-2-button-led.md): 5VIN isn't tied to that VBUS), so don't do it.

Before plugging in, check with the multimeter that there's no short between 5V and GND, and that the diode conducts only from VBUS to the 5V pad.

| Check | Pass | Result |
|---|---|---|
| 5V pad, DC volts | ≥ 3.7 V (spec, section 4) | Pass: 4.72 V on 5VIN, 1N5817, firmware idle |
| 3.3V pad, DC volts | about 3.3 V | Pass: 3.36 V |
| Host sees the keyboard | `lsusb` shows `303a:4004` | Pass |

On the M5Stamp P4 the pad is labelled 5VIN. I took the 5V reading with the firmware idle; the spec asks for ≥ 3.7 V while recognising speech, so measure again once the ASR runs. [Step 2](step-2-button-led.md) checked that 5VIN isn't tied to the board's USB-C VBUS (1.42 V on USB-C alone). Still, never plug both.

There's no console in this setup, so `t` isn't available; typing was checked above.
