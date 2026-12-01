# LowMesh Pocket-Ranger (standard model)

nRF52840 + SX1262 device that is pin-compatible with the RAKwireless RAK4631
WisBlock core. This variant reuses the `variants/rak4631` board class and
`variant.h` unchanged and only adds an env with the pins that differ. It has no
source files of its own. The standard model (not the PRO) has no GPS and no display.

Environment: `LowMesh_Pocket_Ranger_companion_radio_ble`

## Pins (per device spec)

| Function    | Pin | Notes |
|-------------|-----|-------|
| User button | 33 (P1.01, `WB_SW1`) | internal pull-up, active-low; the only button; no analog button (`PIN_USER_BTN_ANA` not defined) |
| Buzzer      | 21 (P0.21, `WB_IO3`) | passive piezo, square-wave RTTTL tones, no enable pin, idles LOW |
| Status LED  | 35 (P1.03, green, `PIN_LED1`) | active-high (`LED_STATE_ON 1`) |
| Battery sense, LoRa radio, radio power | as RAK4631 | unchanged |

Pins 33, 21 and 35 are high confidence. The active-low button and the passive
piezo are inferred from the pin configuration. Verify them on hardware.

## Design decisions

- **Board reuse.** `RAK4631Board::getManufacturerName()` returns
  `MANUFACTURER_STRING` when defined (pattern used by the Ikoka boards), so the
  env reports "LowMesh Pocket-Ranger". RAK4631 behaviour is unchanged. The BLE name scheme is upstream's default.
- **No GPS.** `-UENV_INCLUDE_GPS`. Environmental sensor auto-detection is kept (it copes with no sensor fitted).
- **Button and buzzer without a display.** The companion UI task (button
  handling, buzzer, status LED) is compiled only when `DISPLAY_CLASS` is
  defined, so the env uses `AutoDetectDisplay`, as the upstream RAK builds do.
  `main.cpp` treats a failed `display.begin()` as "no display" and passes a
  null display to the UI task, so only button/buzzer/LED logic runs. Upstream
  behaviour applies: triple-click toggles buzzer mute, long press in the first
  8 s after boot enters CLI rescue. `get/set buzzer` in the companion CLI
  works as upstream, and mute is persisted in node prefs.
- **Status LED.** Upstream's companion-new UI task already drives `PIN_STATUS_LED`
  (short heartbeat blink, longer when messages are unread); it is pointed at pin 35.
- **Mute confirmation chirps.** New `genericBuzzer::turnOn()` (rising chirp)
  and `turnOff()` (falling chirp; started before the muted flag is set, then
  played out by `loop()`). They are used by `UITask::toggleBuzzer()` only when
  `BUZZER_TOGGLE_CHIRP` is defined (set here), so other boards are unaffected. The
  RTTTL strings are original. The approach follows upstream PR #3536.
- **Shutdown null guard.** `UITask::shutdown()` now checks `_display != NULL`
  before `isEink()`, since this variant has no display.
- **Power.** The MCU idle sleep in `examples/companion_radio/main.cpp` is untouched.

## RX power saving (RXPS)

The SX1262 receives in a duty cycle instead of listening continuously: short RX
windows with sleep in between, sized so that a sender's preamble always overlaps
a window. Ported from the IoTThinks PowerSaving firmware
(https://github.com/IoTThinks/MeshCore, branches `PowerSaving-v18`/`Dev-PS18`,
MIT; Kevin Le "IoTThinks" and Jarosław Domański "Dom4n"). Code:
`src/helpers/radiolib/RXPowerSaving.*`, `RXPowerSavingCLI.*`,
`SX1262RxPowerSaving.h`, plus hooks in `RadioLibWrappers.*`,
`CustomSX1262*.h`, `CommonRadioPrefs.*`, `CompanionNodePrefs.h` and the
companion `MyMesh.cpp`.

- **Default: on, "balanced"** (level 6, 16-symbol preamble profile) on a fresh
  install, set by `-D RXPS_DEFAULT_ENABLED=1 -D RXPS_DEFAULT_LEVEL=6
  -D RXPS_DEFAULT_PREAMBLE=16` in this env only. Every other env defaults to off
  (upstream behaviour). The env also sets `-D MC_TCXO_DELAY_US=1600` (the
  IoTThinks value; RadioLib's default is 5000 us), which shortens every
  duty-cycle wake.
- **CLI** (companion CLI, from the app's command console, USB serial or remote CLI):
  - `get radio.rxps` - `desired` (saved on/off), `effective` (`armed` or
    `continuous`), `supported`, `err`, `fail` (arm failures), `level`, `catch`
    (preamble symbols still caught), `preamble`, `rx`/`sleep` in us, and
    `erx`/`eslp` when the driver adjusted the window.
  - `set radio.rxps off|on|conservative|balanced|max|overdrive|riskyWorkingMax`
    (`on` = `conservative` = level 3, `balanced` = 6, `max` = 8).
  - `set radio.rxps level <1-10> [preamble <16|32>]`, or manual
    `set radio.rxps <rx_us> <sleep_us>`.
- **Turning it off:** `set radio.rxps off`. Settings are stored in
  `/prefs.json` (`radio.rxps_en`, `rxps_level`, `rxps_preamble`, `rxps_rx_us`,
  `rxps_sleep_us`); a saved value, including off, wins over the build default.
  Prefs written by older firmware have no such keys, so the default applies.

Caveats (from the IoTThinks docs and this port):

- Levels 9 (`overdrive`) and 10 (`riskyWorkingMax`) run outside the SX1262
  datasheet timing rule; level 10 drops ~2% of packets by design. Levels 1-8
  stay inside it.
- A profile that does not fit the current SF/BW is rejected; after a radio
  change it leaves the radio in continuous RX with `err=-10001` while keeping
  the saved choice. After three failed arm attempts the radio stays in
  continuous RX until the setting changes. `set radio` applies at reboot.
- Listen-before-talk: preamble/header detection (`isReceiving()`) works in the
  RX windows as upstream, but the `int.thresh` RSSI check is skipped while the
  chip sleeps, and the noise floor is re-measured only once a minute (up to 5 s
  of continuous RX, during which the MCU does not idle-sleep). Hardware CAD
  (`set cad on`) stops the duty cycle, scans, and re-arms.
- The fork's timings were measured on other SX1262 modules (T096, Tracker V2,
  Waveshare, ThinkNode M3); the 1600 us TCXO delay has not been measured on
  this device. If reception is poor, try `set radio.rxps off` first; if radio
  init itself misbehaves, rebuild without `MC_TCXO_DELAY_US`.

## Flashing

Standard RAK4631 / Adafruit nRF52 bootloader: double-tap reset to enter the
bootloader (the `*BOOT` drive appears), then either copy a UF2 converted from
`.pio/build/LowMesh_Pocket_Ranger_companion_radio_ble/firmware.hex`
(`uf2conv.py -f 0xADA52840 -c firmware.hex -o firmware.uf2`) onto the drive, or flash
`firmware.zip` over serial DFU (`adafruit-nrfutil dfu serial --package firmware.zip -p <port> -b 115200`).
