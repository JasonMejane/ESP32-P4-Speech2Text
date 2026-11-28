# SD card on SDMMC slot 1 via GPIO matrix, not SPI or slot 0

The M5Stamp P4 has no SD slot, and its SDMMC slot 0 pins (GPIO39–44) sit partly behind a 0.4 mm BTB connector we can't easily use. We wire an external microSD breakout to free GPIOs on SDMMC slot 1 in 4-bit mode (1-bit fallback), not SPI: loading the 26.65 MB Model is estimated at 8–35 s over SPI versus a few seconds over 4-bit SDMMC. Slot 1 also avoids slot 0's VDDPST_5 / on-chip LDO wiring question.

2026-11-28: D0 moved from G22 to G16, since G22 is dead on this board.
