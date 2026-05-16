# Universal nRF Dongle — Bootloader Test Guide

Adafruit nRF52 Bootloader, port for the **Universal nRF Dongle v1.0.1 Rev B** by Zevatronics (Kludge Labs).

This guide is written for the person flashing and testing the board for the first time. You do **not** need to build from source — a prebuilt bootloader image is attached to the GitHub Release.

---

## 1. What you're holding

A USB-A dongle with:

- **MCU**: Nordic nRF52840-QIAA-R (aQFN73)
- **RF front-end**: RFX2401C PA/LNA, RP-SMA antenna
- **LEDs**: red power indicator (always on with VBUS), green status LED, RGB LED
- **SWD**: 10-pin Tag-Connect footprint (`J3`)
- **Reset button**: `SW1` — also the only DFU-entry trigger (double-tap reset)
- **No DFU button** — DFU is entered exclusively by tapping `SW1` twice within ~500 ms

Schematic file: `nrf-slime-dongle.kicad_sch` (Zevatronics, design rev 1.0.1 B).

---

## 2. What you need

### Hardware

| Item | Notes |
|---|---|
| The dongle | obviously |
| A SWD probe | SEGGER J-Link (any: EDU/Mini/Plus/Pro), Black Magic Probe, or a CMSIS-DAP probe with pyOCD |
| Tag-Connect **TC2050-IDC-NL** cable | 10-pin, no-legs variant. The standard TC2050-IDC won't seat without legs added. |
| Optional: TC2050 retaining clip | useful if you're flashing many units; not required for a single test |
| USB-A port on the host PC | the dongle plugs directly in |

### Software

| Tool | Where to get it | Why |
|---|---|---|
| **SEGGER J-Link Software & Documentation Pack** | <https://www.segger.com/downloads/jlink/> | provides `JLink.exe` (J-Link Commander). Install with default options. |
| (Alternative) **pyOCD** | `pip install pyocd` | works with CMSIS-DAP probes if you don't have a J-Link |
| The release `.hex` file | GitHub Releases page (see §3) | the bootloader binary itself |

If your probe is something other than a SEGGER J-Link, the commands below need substituting — but the bootloader image and the verification steps are identical.

---

## 3. Get the bootloader image

Go to the **Releases** tab of this repository and download the latest pre-release for this board. The file you want is:

```
universal_nrf52840-QIAA-R_bootloader-<version>_s140_6.1.1.hex
```

This is the **merged image** containing the SoftDevice (s140 v6.1.1), MBR, bootloader, and initial bootloader settings — everything needed for a single-shot first flash. Save it somewhere convenient, e.g. `C:\tmp\bootloader.hex` or `~/tmp/bootloader.hex`.

There's also an `update-...-_nosd.uf2` artifact in the release — **you don't use that for first flash**. It's only for updating the bootloader later by drag-and-drop, once a bootloader is already running.

---

## 4. Connect the SWD probe

1. Plug the Tag-Connect's 10-pin keyed end into the J-Link's 20-pin SWD/JTAG ribbon adapter (the JLink box ships with one).
2. Press the no-legs probe-tip end onto **`J3`** on the dongle's PCB. The Tag-Connect pin 1 (red wire) aligns with the dot/triangle on the silkscreen.
3. **Plug the dongle into a USB port on your PC.** This powers it.
4. **Don't** ask J-Link to supply target power — the dongle is self-powered from USB and double-feeding is a bad idea.

Sanity check before any flashing: the **red LED (LED1)** should be solid on. If it isn't, stop — there's a power problem unrelated to flashing.

---

## 5. Pre-flash sanity check (read-only — cannot brick anything)

This step confirms the SWD wiring works and identifies the chip. It does not modify anything.

Open PowerShell (or your shell of choice) and run:

```powershell
& 'C:\Program Files\SEGGER\JLink_V<version>\JLink.exe' -CommanderScript - <<'EOF'
device nrf52840_xxaa
si 1
speed 4000
connect
mem32 0x10000100 1
mem32 0x10001208 1
mem32 0x10001304 1
qc
EOF
```

(Substitute your actual JLink install path. On Linux/Mac use `JLinkExe` instead of `JLink.exe`.)

What to expect:

| Address | Meaning | Expected |
|---|---|---|
| `0x10000100` | `FICR.INFO.PART` | `00052840` — confirms it's an nRF52840 |
| `0x10001208` | `UICR.APPROTECT` | `FFFFFFFF` = unprotected. Anything else means APPROTECT is engaged — see §6 below. |
| `0x10001304` | `UICR.REGOUT0` | `FFFFFFFF` = factory default (1.8 V). The dongle runs in Normal Voltage Mode, so this value is unused — the reading is informational. |

If the script reports **"Cannot connect to target"**, stop here and check:
- Tag-Connect orientation (red wire = pin 1)
- USB power present (LED1 red on)
- J-Link USB cable plugged into your PC
- Correct J-Link drivers installed

---

## 6. Recover the chip (only if APPROTECT was non-default, or to be safe)

If §5 showed `UICR.APPROTECT` ≠ `FFFFFFFF`, the chip is locked from the factory and needs recovery before it can be flashed. Running this step on an already-unprotected chip is harmless — it just erases everything (which is what we want before flashing anyway).

```powershell
& 'C:\Program Files\SEGGER\JLink_V<version>\JLink.exe' -CommanderScript - <<'EOF'
device nrf52840_xxaa
si 1
speed 4000
connect
unlock nrf52
r
qc
EOF
```

After this, the chip is **guaranteed flashable** regardless of its prior state. `unlock nrf52` operates on the CTRL-AP, below APPROTECT, and always works as long as the SWD pads are physically intact.

---

## 7. Flash the bootloader

```powershell
& 'C:\Program Files\SEGGER\JLink_V<version>\JLink.exe' -CommanderScript - <<'EOF'
device nrf52840_xxaa
si 1
speed 4000
connect
erase
loadfile C:\tmp\bootloader.hex
r
g
qc
EOF
```

(Substitute the actual path to the `.hex` you downloaded in §3.)

Expected output highlights:

```
Cortex-M4 identified.
Erasing flash...
Programming flash [SoftDevice region] ...
Programming flash [bootloader region] ...
Verify successful
Reset target
Go
```

If `Programming flash` fails: re-run §6 (`unlock`), then retry §7.

---

## 8. Verify USB enumeration

Within ~2 seconds of `Go`, the host OS should enumerate **two endpoints** on the dongle:

### Windows

```powershell
# Should show a removable drive labelled UNIVNRFBOOT
Get-Volume | Where-Object FileSystemLabel -eq 'UNIVNRFBOOT'

# Should show a USB serial port (COMx)
Get-CimInstance Win32_SerialPort | Select Name, DeviceID, Description
```

### macOS / Linux

```bash
# Linux: should see a USB mass-storage block device
lsblk
# and a serial device
ls -l /dev/ttyACM*

# macOS: should see /dev/cu.usbmodem... and the drive on the desktop
ls /Volumes/
```

### Open the drive

Open the `UNIVNRFBOOT` drive in a file explorer. You should see:

```
INFO_UF2.TXT
INDEX.HTM
CURRENT.UF2
```

Open `INFO_UF2.TXT`. The contents should be:

```
UF2 Bootloader <version> lib/nrfx (<git hash>) lib/tinyusb (<git hash>) lib/uf2 (<git hash>)
Model: Universal nRF Dongle
Board-ID: nRF52840-Universal-v1
SoftDevice: s140 6.1.1
Date: <build date>
```

✅ **If the drive mounts and `INFO_UF2.TXT` shows `Board-ID: nRF52840-Universal-v1`, the bootloader is healthy and running.**

❌ **If no drive enumerates**, see §11 Troubleshooting.

---

## 9. Verify LED behavior

| LED | Expected | What it confirms |
|---|---|---|
| **LED1 (red)** | Solid on whenever USB plugged in | `VDD_MCU` rail is live (hardwired, not under firmware control) |
| **LED3 (green)** — USR_LED on `P0.06` | Slow blink/pulse while drive is mounted (bootloader mode) | `LED_PRIMARY_PIN` and `LED_STATE_ON` are correct |
| **LED2 (RGB)** — on `P0.08`/`P1.09`/`P0.12` | Color sequence cycle while in DFU mode | `LED_RGB_RED_PIN` / `LED_RGB_GREEN_PIN` / `LED_RGB_BLUE_PIN` are correct |

If any of these look wrong (e.g. RGB colors swapped, green LED steady when it should blink), record exactly what you see and report it — these are `board.h` fixes, not hardware issues.

---

## 10. Round-trip DFU test (optional but recommended)

Confirms that double-tap reset re-enters DFU mode, which is your only way to get back into bootloader mode after firmware is loaded.

1. Press `SW1` **once** — drive unmounts, chip resets, but there's no application yet so it stays in DFU and re-mounts. Confirms reset works.
2. Press `SW1` **twice quickly** (within ~500 ms) at any time — drive should always re-appear. This is the double-reset DFU trigger.
3. Optionally drag any nRF52840-family `.uf2` file (a CircuitPython or Arduino blinky build, family ID `0xADA52840`) onto the `UNIVNRFBOOT` drive. The drive disappears, chip runs the new app. Then double-tap reset and the drive should come back.

---

## 11. Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| `Cannot connect to target` in §5 | Bad Tag-Connect contact / no power / wrong probe driver | Reseat probe, confirm LED1 is on, check J-Link drivers |
| §5 connects but `FICR.INFO.PART` ≠ `0x52840` | You're connected to the wrong chip | Re-check it's the right board |
| §5 shows `UICR.APPROTECT` weird value | Factory APPROTECT or somebody touched UICR | Run §6 (`unlock nrf52`) — harmless |
| §7 succeeds but no USB enumeration | (a) HF crystal (`X1`) not oscillating, (b) USB connector solder issue, (c) bootloader crashed on init | Probe `X1` with a scope if you have one. Otherwise re-run §6 + §7 to rule out partial flash. Then report. |
| LED1 (red) doesn't come on with USB | LDO (`U5`) or USB-VBUS issue, not a software problem | Hardware debug — measure `VDD_MCU` (`TP1`) and `USB_VBUS` (`TP3`) |
| Drive enumerates but `Board-ID` in `INFO_UF2.TXT` is wrong | You flashed an image built for a different board | Confirm the file in §3 came from the right release |
| Wrong LED colors or wrong LED blinking | Pin mapping mismatch in `board.h` | Record exact symptoms, send back — fix is in source |

---

## 12. Recovery — "did I brick it?"

**No, you didn't.** As long as `J3` is intact and a SWD probe can talk to the chip, you can always wipe and start over:

```powershell
& 'C:\Program Files\SEGGER\JLink_V<version>\JLink.exe' -CommanderScript - <<'EOF'
device nrf52840_xxaa
si 1
speed 4000
connect
unlock nrf52
r
qc
EOF
```

This wipes flash and UICR back to factory state. Then re-run §7 to flash again.

The only hardware-level brick scenarios on this board are:
- Physical damage to the SWD pads (`J3`)
- Damage to the SWDIO/SWDCLK pins on the MCU itself

Neither can result from a software flash.

---

## 13. Reporting results

After the run, please send back:

1. **Pass/fail** at each section: §5, §7, §8, §9, §10
2. **`INFO_UF2.TXT` contents** (copy-paste the actual file)
3. **Photos** of LED1, LED2, LED3 behavior during DFU mode (a phone video is fine if blink/cycle patterns are involved)
4. **Any J-Link Commander error output** verbatim, if anything failed
5. **Host OS** (Windows / macOS / Linux + version) and **probe model** used
6. **Chip date/build code** if visible on the package (helps identify silicon revision for APPROTECT behavior)

That's the dataset needed to either bless the build or pinpoint where to fix.

---

## Reference: bootloader configuration (informational)

Pin assignments in `board.h`:

| Signal | nRF52840 pin |
|---|---|
| USR_LED (green status) | `P0.06` |
| USR_RGB_R | `P0.08` |
| USR_RGB_G | `P1.09` |
| USR_RGB_B | `P0.12` |
| nRESET button (`SW1`) | `P0.18` |
| USB D+ / D- | dedicated USB pads (not GPIO) |
| TX_EN (PA control) | `P0.24` (Hi-Z at boot, PA disabled via pull-down `R4`) |
| RX_EN (PA control) | `P0.22` (Hi-Z at boot, PA disabled via pull-down `R5`) |

Power / clocks:

- USB-powered only, dual NCP161 LDOs (`U5` → VDD_MCU, `U6` → VDD_RF)
- Normal Voltage Mode (VDD = VDDH = 3.3 V), no DC/DC converters used
- HFXO: 32 MHz crystal `X1` (required for USB and BLE)
- LFXO: 32.768 kHz crystal `X2` populated, but **bootloader uses the internal LFRC**; application firmware should switch to LFXO for ±50 ppm BLE timing

USB descriptors:

- VID: `0x239A`, PID: `0x0029` (shared with Adafruit MDK nRF52840 Dongle — will be reassigned before any production run)
- UF2 Family ID: `0xADA52840`
- Volume label: `UNIVNRFBOOT`
