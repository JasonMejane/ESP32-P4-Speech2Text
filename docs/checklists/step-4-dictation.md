# Board checklist, step 4: the full Press → Transcript flow

Firmware: as step 3 (default build). Wiring: steps 2 and 3. Powered by the keyboard cable only, as the product. Status: **built (ESP-IDF v6.1), not yet run on the board.**

**Never plug both cables.** There is no console here: the LED tells the state, the editor shows the text.

## Run

1. Flash over USB-C as in step 3, with the keyboard cable unplugged. Unplug the USB-C.
2. Plug **only** the keyboard cable into the Host. Put an empty text editor in focus.
3. Speak clearly at about 30 cm.

## Check

| Check | Pass | Result |
|---|---|---|
| Boot | blue breathing, dim green under 11 s (`mic ready` about 1 s after `Model loaded`) | |
| LED at halved brightness | Ready dim green visible in room light; Booting breathing never goes dark | |
| Dictate a sentence | solid red; words appear while speaking, about 2 s behind | |
| Release | amber about 2 s, the last words, one Trailing Space, dim green | |
| Punctuation | no space before `,` `.` `?`; casing as the Model gives it | |
| Two Presses | the second Transcript follows the first after its one space, no double space | |
| Empty Press (silent 2 s) | nothing typed, no space | |
| Press during amber | ignored | |
| Speak 60 s non-stop | the text keeps about 2–3 s behind, the lag does not grow | |
| Press Cap | hold over 120 s while speaking: amber at 120 s, the rest typed | |
| CapsLock on | same text, letters in the right case | |
| No card (power off, remove, power on) | red blinking, stays so | |
| Host asleep during a Press (optional: suspend the Host while red) | typing stops; Error (red blinking), then dim green after the Host wakes | |

## Check: power while recognising

With the multimeter on the pads during a long Press (the Model computes the whole time):

| Check | Pass | Result |
|---|---|---|
| 5VIN, DC volts | ≥ 3.7 V (spec, section 4); step 1 idle: 4.72 V | |
| 3.3V, DC volts | about 3.3 V | |
| No brownout | the LED never goes back to blue breathing (a reset) | |
