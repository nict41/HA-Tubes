# Features

Everything HA Tubes and the Tube Display app can do. For how to use it, see the
[User Guide](user-guide.md). For your own scripts, see the [HTTP and MQTT reference](api.md).

## Panels: full-screen pictures from Home Assistant
* Each tube can show a 135×240 picture sent over the network (`POST /panel`), instead of a digit.
* Two display modes: **Panels** (all six tubes) and **Four + Panel** (a 4-digit clock plus one
  picture tube).
* Compressed pictures: lossless **QOI** for dashboards (1 to 3 KB a tube instead of 64.8 KB) and
  **JPEG** for photos and camera images.
* **A whole screen in one request** (`POST /panel/batch`), drawn in about a seventh of a second, with
  **transitions played by the clock itself**: wipes, cascades and split-flap **flips**, smooth and
  exactly timed, whatever the Wi-Fi is doing.
* **Animated GIFs played by the clock**, on up to two tubes, with no Wi-Fi traffic while they play.
* Pictures are never written to flash, so updating them every few seconds causes no wear.
* The clock reports over MQTT which tubes are waiting for a picture (`panels_needed`), so Home Assistant
  can resend after a restart or screen-saver.
* In Panels mode the clock's button asks Home Assistant for the next screen.
* A **Panels** page in the clock's web UI shows the live panel status, and draws a test pattern with
  any transition, to check the tubes without Home Assistant.

## Tube Display, the Home Assistant app
* Renders screens from Home Assistant states with templates: rings, big numbers, text, icons
  (Material Design Icons), bars, sparklines, graphs of history, progress with an ETA, analogue clocks,
  weather, scrolling tickers, pictures, camera images and GIFs.
* Ten bundled fonts plus your own, and free designs across all six tubes as one 810×240 canvas.
* Rotates through screens with per-screen durations, refresh rates, conditions and transitions, or
  switches only when you press the clock's button (**Cycle automatically** off).
* A visual **screen editor** in the Home Assistant sidebar:
  * a live six-tube preview with real values, and **Show on clock** while you edit
  * a drag-and-drop designer for free layouts
  * an entity picker, colour thresholds and a condition builder
  * a gallery of ready-made screens, import and export, and a YAML view
* Home Assistant entities and actions to show a screen, flash a message, pause, and turn rotation on
  or off.
* A **Brightness** card: day and night brightness that follows the sun, dimmer screens and quiet
  hours at night.
* Offers each new HA Tubes release to the clock's **Firmware** update entity, and pauses while the
  clock updates.

![The Tube Display screen editor](ha-tubes/editor.webp)

## Firmware updates over Wi-Fi
* A two-slot flash layout on the 8 MB IPSTube clocks. After one USB install, every later update goes
  over Wi-Fi.
* Three ways to update:
  * upload a `.bin` on the clock's **Info** page
  * `curl --data-binary @firmware.bin http://<clock>/update`
  * press **Install** on the clock's **Firmware** update entity in Home Assistant (the Tube Display
    app offers each new release there)
* Optional MD5 check, progress on the tubes and in Home Assistant, automatic restart into the new
  firmware.
* The file system image (web UI, built-in faces and icons) can be updated over Wi-Fi too
  (`?target=fs`, or pick a `littlefs*.bin` on the Info page).

## A refreshed web UI
* A new HA Tubes theme in light and dark, a regrouped menu, and new **Panels** and **About** pages.
  The screenshots are from the Home Assistant-only build.

<img src="ui/clock.webp" alt="The Clock page" width="250"> <img src="ui/menu.webp" alt="The menu" width="250"> <img src="ui/panels.webp" alt="The Panels page" width="250">

## Kept from the original firmware
* Time and date display modes, with NTP time sync and automatic time zone / DST handling. The clock's own time is what shows when Tube Display pauses or has a `clock` entry in its
  rotation.
* Clock faces you can upload and choose (on the four-button clocks, with the buttons too).
* LED backlight effects, a digital-rain screen saver, and on/off hours.
* MQTT with Home Assistant discovery for every setting, custom text and file uploads.

## How it fits together

```text
Home Assistant states ──► Tube Display app ──renders 6 × 135×240 pictures──► POST /panel ──► clock
        ▲                    │  screens in /homeassistant/tube_display/screens.yaml
        │                    └─ MQTT: switches the clock to Panels, reads panels_needed,
        └──────── MQTT ◄────────── hears clock/<id>/button = next (the clock's button)
```

* The app renders each screen with Pillow from Home Assistant templates and sends one picture per
  tube.
* It re-renders on each screen's refresh interval and resends only when needed.
* `screens.yaml` is plain YAML. The editor writes it, and you can also edit it by hand: changes are
  picked up without a restart.
