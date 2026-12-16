# HOLYIOT installer

The HOLYIOT nRF52840 USB dongle ships with Nordic's USB DFU bootloader from the nRF5 SDK, at
0xE0000, with apps at 0x1000 and no SoftDevice. `holyiot-installer.uf2` moves it to this
bootloader at the standard layout: SoftDevice S140 6.1.1 at 0x1000, apps at 0x26000 and the
bootloader at 0xF4000. The dongle has no button and no reset pin wired, so the move has to work
from Nordic's bootloader over USB alone.

## Running it

Flash `holyiot-installer.uf2` from a dongle waiting in Nordic's bootloader, with
`spare-dongle flash holyiot-installer.uf2` or any tool that speaks Nordic's USB DFU. The dongle's
LED blinks while it works, and after about 20 seconds it comes back as this bootloader, with the
`HOLYIOT` drive. Anything flashed onto it from then on is built for 0x26000.

A reset or a power cut at any point reruns the step it stopped in on the next start. A check that
fails in the installer, before it hands the dongle over, leaves Nordic's bootloader waiting for an
upload, so the installer can be flashed again. One that fails after the handover, in the
relocator, blinks the LED three times in a row, over and over, and the dongle then needs SWD.

## How it works

Nordic's bootloader write-locks its own flash and the MBR's while an app runs, so the move takes
three programs:

- The installer runs as Nordic's app at 0x1000. It stages S140 above itself, writes the relocator
  below Nordic's bootloader, and points the UICR's bootloader address at the relocator, a write
  that only clears bits.
- The relocator is started by the MBR with no write locks set. It copies S140 into place, writes
  this bootloader, writes the rescue program, then erases the UICR and writes it for this
  bootloader.
- The rescue program sits at 0x26000, where S140 starts the app when the UICR names no bootloader,
  so a power cut between the UICR's erase and its rewrite still finishes the rewrite. It then
  sends this bootloader into UF2 DFU.

Each program reads what flash and the UICR hold on every start and takes the next step from there.

## Building

A CMake build for `holyiot_nrf52840_usb` builds `holyiot-installer.uf2` beside the bootloader.
`-DINSTALLER_STEPPING=ON` also builds `holyiot-installer-stepping.uf2`, which stops with its LED on
after every step until its watchdog resets it, so each resume point runs; it is a test build, and
it only proves anything on a dongle still under Nordic's bootloader.
