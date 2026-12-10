# Board checklist, step 2: the button, the LED and the state machine

Firmware: `firmware/`, built with the stand-in recogniser (`CONFIG_SPEECH2TEXT_STAND_IN_RECOGNISER`), so no SD card and no microphone. The stand-in "loads" in 3 s, and each Press types `press N` 2 s after release; a Press under 1 s types nothing. Passed on the board on 2026-11-28, at the LED brightness from before it was halved (96/12/4/40).

## Wiring (both cables unplugged)

| Part | Stamp |
|---|---|
| Push-to-Talk Button | G0 and GND (internal pull-up) |
| WS2812 DIN | G1 |
| WS2812 VDD | 5VIN (spec, section 4) |
| WS2812 GND | GND |

G0/G1 are the 32 kHz crystal pins, so the firmware uses the internal RC clock (`CONFIG_RTC_CLK_SRC_INT_RC`). Before plugging in, check there's no short between 5VIN, 3.3V and GND.

**Never plug both cables.** 5VIN isn't tied to USB-C VBUS (1.42 V on USB-C alone), but both cables at once is still untested.

## Run

```bash
source ~/esp/esp-idf-v6.1/export.sh && cd firmware
idf.py -B build-stand-in -D SDKCONFIG=build-stand-in/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.stand_in" -p /dev/ttyACM0 flash monitor
```

1. Keyboard cable unplugged. Plug the board's USB-C, flash, open the monitor.
2. Do the console checks below. Then unplug the USB-C.
3. Plug in only the keyboard cable (USB-A end into the Host). The board runs from 5VIN, with no console. Put an empty text editor in focus and do the LED and button checks by eye.

## Check: USB-C only (console, no LED expectations)

On USB-C power alone 5VIN reads ≈ 1.4 V, so the LED may stay dark. Ignore it here.

| Check | Pass | Result |
|---|---|---|
| 5VIN with only the USB-C plugged, DC volts | note the value: about 5 V means 5VIN is tied to USB-C VBUS | 1.42 V: not tied to VBUS (cause unknown); keep "never both cables" |
| Boot | log `stand-in recogniser`, `button G0, LED G1. Console: 'l' mic level, 'f' fake a Model failure`, `state: Booting` | pass |
| Stand-in loaded, no Host | after 3 s: `Model loaded`, `state: Error` | pass |
| Button | `button down` / `button up` once per press, no bounce; no state change (Error) | pass |
| `l` in the monitor | `mic: no level yet (the microphone runs only once the Model is loaded)` (expected here: no mic in this build; the bracket is the firmware's generic note) | pass |
| `f` in the monitor | `Model failure (faked): Error until reboot` | pass |

The `l` wording changed after this pass: the firmware now prints `mic: not ready (no level yet)` here.

## Check: keyboard cable only (USB-A, LED and editor)

There's no console here: watch the LED colours, and each Press shows up as `press N` typed into the editor.

| Check | Pass | Result |
|---|---|---|
| Boot | LED blue, breathing; then dim green after about 3 s | pass |
| Press 2 s | solid red while held, amber for 2 s after release, then `press 1` and one space in the editor, dim green | pass |
| Second Press 2 s | `press 2 ` follows: the numbers count Presses, one per press, no bounce | pass |
| Press under 1 s | red, amber, nothing typed (no space), dim green | pass |
| Press during amber | ignored: no extra `press N` | pass |
| Press Cap | hold over 120 s: amber at 120 s while still held, then `press N` | pass |
| Hold the button while plugging in | no Press until it is released and pressed again | pass |
| Colours steady | no flicker, no wrong colour, no dark LED over a few minutes (see the margin below) | pass |

## WS2812 logic-level margin

Closed on 2026-11-28 for this Host (5VIN 4.72 V): the colours stayed steady through all the checks above. Reopen it if colours misbehave on another Host (5.0–5.25 V on 5VIN raises VIH to 3.5–3.7 V). I've kept the fixes below for reference.

The LED runs from 5VIN (≈ 4.72 V measured on the keyboard cable), so its DIN needs a high of at least 0.7 × VDD ≈ 3.3 V. The GPIO gives exactly 3.3 V, which leaves no margin. If the colours are flaky (wrong colours, flicker, dark LED), try one of these:

- a level shifter on DIN (e.g. 74AHCT1G125 powered from 5VIN);
- a diode in series with the LED's VDD (≈ 0.7 V drop lowers the threshold to ≈ 2.8 V);
- a 3.3 V-tolerant part: SK6812 or WS2812B-V5.
