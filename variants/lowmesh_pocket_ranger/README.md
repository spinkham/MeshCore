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

## Flashing

Standard RAK4631 / Adafruit nRF52 bootloader: double-tap reset to enter the
bootloader (the `*BOOT` drive appears), then either copy a UF2 converted from
`.pio/build/LowMesh_Pocket_Ranger_companion_radio_ble/firmware.hex`
(`uf2conv.py -f 0xADA52840 -c firmware.hex -o firmware.uf2`) onto the drive, or flash
`firmware.zip` over serial DFU (`adafruit-nrfutil dfu serial --package firmware.zip -p <port> -b 115200`).
