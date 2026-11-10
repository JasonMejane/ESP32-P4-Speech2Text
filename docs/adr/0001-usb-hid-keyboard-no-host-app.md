# Deliver text as a USB HID keyboard, with no Host app

The device types Transcripts by acting as a standard USB HID keyboard, so it works on any Host (Linux first, Windows next) with no software to install. The cost: HID sends key positions, not characters, so the device must know the Host's Keyboard Layout. That layout is fixed at build time (default: Canadian Multilingual Standard), and characters missing from the layout cannot be typed. A Host companion app over CDC serial would type exact Unicode, but it was rejected because it requires installing software on every Host.

## Consequences

- Each supported Keyboard Layout needs its own text-to-keystroke table. We write our own rather than reuse QMK's tables, which are GPL-2.0.
- A Host whose layout differs from the built-in one gets wrong characters, and the device cannot detect this.
