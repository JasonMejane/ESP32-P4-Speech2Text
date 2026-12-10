# Board checklist, step 4: the full Press → Transcript flow

Firmware as in step 3 (default build), wiring from steps 2 and 3. The device runs from the keyboard cable only, as the finished product does. Passed on the board on 2026-11-28.

**Never plug both cables.** There's no console here: the LED shows the state and the editor shows the text.

## Run

1. Flash over USB-C as in step 3, with the keyboard cable unplugged. Unplug the USB-C.
2. Plug only the keyboard cable into the Host. Put an empty text editor in focus.
3. Speak clearly at about 30 cm.

## Check

| Check | Pass | Result |
|---|---|---|
| Boot | blue breathing, dim green under 11 s (`mic ready` about 1 s after `Model loaded`) | pass |
| LED at halved brightness | Ready dim green visible in room light; Booting breathing never goes dark | pass |
| Dictate a sentence | solid red; words appear while speaking, about 2 s behind | pass |
| Release | amber about 2 s, the last words, one Trailing Space, dim green | pass |
| Punctuation | no space before `,` `.` `?`; casing as the Model gives it | pass |
| Two Presses | the second Transcript follows the first after its one space, no double space | pass |
| Empty Press (silent 2 s) | nothing typed, no space | pass |
| Press during amber | ignored | pass |
| Speak 60 s non-stop | the text keeps about 2–3 s behind, the lag does not grow | pass |
| Press Cap | hold over 120 s while speaking: amber at 120 s, the rest typed | pass |
| CapsLock on | same text, letters in the right case | pass |
| No card (power off, remove, power on) | red blinking, stays so | pass |
| Host asleep during a Press (optional: suspend the Host while red) | typing stops; Error (red blinking), then dim green after the Host wakes | pass |

## Check: power while recognising

Measure on the pads with the multimeter during a long Press, while the Model is computing the whole time:

| Check | Pass | Result |
|---|---|---|
| 5VIN, DC volts | ≥ 3.7 V (spec, section 4); step 1 idle: 4.72 V | pass |
| 3.3V, DC volts | about 3.3 V | pass |
| No brownout | the LED never goes back to blue breathing (a reset) | pass |
