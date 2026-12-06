# Pocket ESP32-S3 E-Reader

A lightweight, battery-powered `.txt` e-book reader built for the **Waveshare ESP32-S3-ePaper-1.54** (V1 & V2) development board.
> [!WARNING]
> **Hardware Status: Untested**  
> This firmware was written ahead of hardware delivery and has not yet been tested on a physical Waveshare 1.54" board. If you own this hardware and try it out, please open an issue or PR with your feedback! Will update when it arrives though any testing is appreciated.Thanks!
> 
## Features
- **SD Card Library:** Automatically scans the root of a FAT32 microSD card for `.txt` books.
- **Auto-Bookmarking:** Saves your exact reading position per book in non-volatile memory (`Preferences`).
- **Font Toggle:** Switch between Small and Large text sizes directly from the menu.
- **Battery Monitor:** Displays live battery percentage via the onboard voltage divider.

## Hardware & Pinout
Designed specifically for the **Waveshare ESP32-S3-ePaper-1.54** (`200x200` B&W display):

| Component | GPIO Pin(s) |
| :--- | :--- |
| **E-Paper Display (SPI)** | `CS: 11`, `DC: 10`, `RST: 9`, `BUSY: 8`, `SCK: 12`, `MOSI: 13`, `PWR: 6` |
| **MicroSD Card (SD_MMC)** | `CLK: 39`, `CMD: 41`, `D0: 40` |
| **Buttons** | `BOOT (Next / Hold for Menu): 0`, `PWR (Prev / Open): 18` |
| **Battery Sense & Latch** | `ADC: 4`, `LATCH: 17` |

## Controls
- **In Menu:**
  - **BOOT (Short Press):** Move cursor down
  - **BOOT (Hold 1.5s):** Jump down 5 items
  - **PWR (Press):** Open selected book / Toggle font size / View credits
- **While Reading:**
  - **BOOT (Short Press):** Next page
  - **PWR (Short Press):** Previous page
  - **BOOT (Hold 1.5s):** Save and return to Menu

## Preparing Books
1. Format a microSD card as **FAT32**.
2. Place plain-text (`.txt`) files in the **root folder** of the card (not inside subfolders).
3. Use standard ASCII text for best rendering.

## Flashing Pre-Compiled Firmware
1. Download `firmware.zip` from the latest green workflow run in the **Actions** tab and extract `ereader.ino.merged.bin`.
2. Put the board into download mode: hold **BOOT**, press and release **RESET**, then release **BOOT**.
3. Flash `ereader.ino.merged.bin` to address `0x0` using **ESP Web Tool** (`espressif.github.io/esptool-js`) or `esptool.py`.

## Credits
- Original Sketch by **Hamdan Muhammed**
- Powered by [GxEPD2](https://github.com)
