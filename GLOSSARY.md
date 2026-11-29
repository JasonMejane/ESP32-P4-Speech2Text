# ESP32-P4 Speech2Text

A USB device that turns speech into typed text on a Host, fully offline, while the user holds a button.

## Language

### Interaction

**Push-to-Talk Button**:
The physical button the user holds to dictate.
_Avoid_: trigger, talk button

**Press**:
One continuous hold of the Push-to-Talk Button, from press to release (or Press Cap).
_Avoid_: session, utterance

**Press Cap**:
The maximum duration of a Press; reaching it ends the Press as if released.
_Avoid_: timeout

**Transcript**:
The text recognised from one Press, typed on the Host.
_Avoid_: result, output, sentence

### Device states

**Booting**:
Device powered, Model not yet in memory, or the microphone in its 1 s start-up discard.
_Avoid_: loading, init

**Ready**:
Model loaded, microphone ready, Host keyboard set up, waiting for a Press.
_Avoid_: idle, standby

**Listening**:
A Press is in progress; audio is captured and recognised text is typed as it becomes final.
_Avoid_: recording, listening mode, active

**Finishing**:
After a Press ends, the device recognises the audio already captured and types the remaining Transcript; no new audio is accepted.
_Avoid_: transcribing, processing, flushing

**Error**:
The device cannot dictate: Model missing or corrupt, storage absent, the microphone not ready 5 s after the Model, the recogniser stuck in Finishing, or the Host has not set up the keyboard.
_Avoid_: fault

### Host side

**Host**:
The computer the device is plugged into and types into.
_Avoid_: PC, computer, client

**Keyboard Layout**:
The Host's keyboard layout the device assumes when converting text to key presses; fixed when the firmware is built. Default: Canadian Multilingual Standard.
_Avoid_: keymap, locale

### Recognition

**Model**:
The speech recognition neural network, stored on the SD card and loaded into memory at boot.
_Avoid_: weights, engine, ASR

### Output

**Trailing Space**:
The single space typed after each Transcript so consecutive Presses don't run together.
_Avoid_: separator
