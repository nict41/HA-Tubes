# HA Tubes

**Home Assistant on your six-tube clock.** HA Tubes is firmware for IPSTube and EleksTube-style IPS
clocks that turns each of the six little screens into a display Home Assistant can draw on, plus a
companion Home Assistant app, **Tube Display**, that designs, renders and rotates those screens for
you, and firmware updates over Wi-Fi.

The recommended build is **IPSTube, Home Assistant only**, for an IPSTube whose screens come from
Home Assistant. It keeps the clock's own time, date, clock faces, LEDs and screen saver, and
leaves out its OpenWeatherMap weather and slide shows (Home Assistant and Tube Display do both) so
there's more memory for pictures, GIFs and transitions. The web installer chooses it for you.
Standard builds, with the weather and slide shows, are there for other clocks and for clocks used
without Home Assistant; see [Builds](#builds).

HA Tubes is based on [EleksTubeIPS](https://github.com/judge2005/EleksTubeIPS) by Paul Andrews
(judge2005), used under the MIT licence. See [Credits](#credits).

![An IPSTube clock showing a Claude usage dashboard: session and week rings, the reset time and the clock](docs/ha-tubes/clock-claude.webp)

![The same clock showing two GPUs' load and memory](docs/ha-tubes/clock-gpu.webp)

*A real IPSTube clock running HA Tubes, with screens from the Tube Display app: Claude usage (top) and
two GPUs' load and memory (bottom). Rendered by the app, they look like this:*

![Claude usage screen](docs/ha-tubes/claude.png)
![Next train screen](docs/ha-tubes/train.png)
![Big clock screen](docs/ha-tubes/clock.png)

## Features

* **Six screens Home Assistant can draw on.** Dashboards, big numbers, graphs, camera pictures and
  animated GIFs, with transitions played by the clock itself.
* **A visual editor.** Design screens in the Home Assistant sidebar, with a live preview, a gallery
  of ready-made screens and no YAML unless you want it.
* **Updates over Wi-Fi.** After one install over USB, new firmware arrives as a Home Assistant
  update (8 MB IPSTube clocks).
* **Still a clock.** Time, date, clock faces, LEDs and the digital-rain screen saver all stay.
* **Everything over MQTT.** The clock's settings appear in Home Assistant by themselves.

![The Tube Display screen editor](docs/ha-tubes/editor.webp)

See [all features](docs/features.md).

## Requirements

* An IPSTube or another [supported clock](#builds)
* For the first install, a computer with Chrome or Edge and a USB cable
* For Home Assistant screens, an MQTT broker, and Home Assistant with the App store (Home Assistant
  OS or Supervised)

## Install the firmware

1. **First install, over USB.** Open the [web installer](https://nict41.github.io/HA-Tubes/) in Chrome
   or Edge on a computer. **IPSTube, Home Assistant only** is already chosen; choose **Full install**.
   * Hold the clock's power button while plugging in the USB cable.
   * The installer asks whether to erase the device. Tick it for a clock that still runs its
     original firmware. Leave it unticked to keep the settings of a clock that already runs
     EleksTubeIPS or HA Tubes.
   * For another clock, or an IPSTube you'll use without Home Assistant, pick it under the other
     builds instead (see [Builds](#builds) and
     [The Home Assistant-only build](docs/user-guide.md#the-home-assistant-only-build)).
   * Back up the original firmware first if you might want it back (see
     [Installation](https://github.com/judge2005/EleksTubeIPS/wiki/Installation) in the original
     project's wiki).

   Clocks already running EleksTubeIPS keep their settings and Wi-Fi details. Uploaded faces and
   icons go back to the built-in ones, because the file system moves to make room for the second
   firmware slot.
2. **Connect to Wi-Fi.** On first start the clock opens its own access point for you to enter your
   Wi-Fi details. See [Connecting to Wi-Fi](docs/user-guide.md#connecting-to-wi-fi).
3. **Later updates** go over Wi-Fi: the Info page, curl, or the Home Assistant Firmware entity. See
   [Updating over Wi-Fi](docs/user-guide.md#updating-over-wi-fi).

## Builds

| Build | For | Web installer choice |
|---|---|---|
| `ipstube_ha` | **Recommended.** An IPSTube (H401, H402) used through Home Assistant. No weather or slide show of its own, one web UI browser at a time, more free memory. | IPSTube, Home Assistant only |
| `ipstube` | An IPSTube used on its own, with the clock's OpenWeatherMap weather and slide shows. | IPSTube, standard |
| `ipstube_dim` | An IPSTube with the hardware dimming mod. | IPSTube with hardware dimming |
| `elekstubev1`, `elekstubev2`, `sihai`, `novellifese`, `punkcyber` | Other clocks, with the weather and slide shows. They have 4 MB of flash, so they can't update over Wi-Fi. | Other clocks |

The two IPSTube builds use the same flash layout and file system, so you can switch between them with
a normal Wi-Fi update and keep your settings. Where the [User Guide](docs/user-guide.md) describes the
weather or slide shows, it applies only to the standard builds.

### Flashing by hand

Release files for flashing by hand are on the [Releases](https://github.com/nict41/HA-Tubes/releases)
page. For an IPSTube they go at these addresses:

| Address | File |
|---|---|
| 0x1000 | `bootloader8MB.bin` |
| 0x8000 | `partitions8MB.bin` |
| 0xE000 | `boot_app0.bin` |
| 0x10000 | `firmware-ipstube_ha-<version>.bin` (or the build you chose) |
| 0x410000 | `littlefs8MB-<version>.bin` |

## Connect it to Home Assistant

1. On the clock's **MQTT** page, enter your broker (for example the Mosquitto broker app). The clock
   appears in Home Assistant through MQTT discovery as one device:
   * settings as selects, numbers and switches
   * a **Firmware** update entity
   * custom text
   * panel status
2. Install the **Tube Display** app:
   1. In Home Assistant go to **Settings → Apps → App store**. Open the ⋮ menu, choose
      **Repositories** and add `https://github.com/nict41/nict41-s-HA-Apps`.
   2. Find **Tube Display**, install it, and on its **Configuration** tab set:
      * `clock_host`: the clock's IP address
      * `clock_mqtt_id`: shown on the clock's MQTT page, e.g. `A1B2C3ipstube`
      * `clock_user` / `clock_password`, if the clock's web UI has a login
      * `firmware_variant`: `ipstube_ha`, the build you installed, so it offers you the right
        firmware updates
   3. Start it, and turn on **Show in sidebar**.
3. Open **Tube Display** from the sidebar to build screens:
   1. Add a screen and tap a tube.
   2. Choose what it shows (an entity, fixed text or a template), its colour or colour thresholds, an
      icon or a picture.
   3. Save. The rotation runs straight away.
4. Use the clock's button. While panels are showing, a press shows the app's next screen. Untick
   **Cycle automatically** in the editor, or turn off the **Tube Display Rotation** switch, and screens
   change only when you press it. See [Clock buttons](docs/user-guide.md#clock-buttons).

Full app documentation: the app's **Documentation** tab, or
[DOCS.md](https://github.com/nict41/nict41-s-HA-Apps/blob/main/tube_display/DOCS.md).

## Documentation

* [Features](docs/features.md): everything HA Tubes and Tube Display can do, and how they fit together.
* [User Guide](docs/user-guide.md): every web UI page and setting, MQTT and Home Assistant, panels,
  Wi-Fi updates, the buttons.
* [Troubleshooting](docs/user-guide.md#troubleshooting): the usual problems and how to fix them.
* [HTTP and MQTT reference](docs/api.md): sending pictures, GIFs, files and settings from your own
  scripts.
* [Building](#building): compiling the firmware yourself.
* The original project's [wiki](https://github.com/judge2005/EleksTubeIPS/wiki) still applies to
  everything HA Tubes inherited: hardware, image collections, the hardware dimming mod.

## Support

Try [Troubleshooting](docs/user-guide.md#troubleshooting) first. Found a problem or have an idea? Open an [issue](https://github.com/nict41/HA-Tubes/issues) here, not in
the original project. Say which clock you have, which build and version it runs (on the clock's
**Info** page), and what the screen shows.

## Building

The firmware is a [PlatformIO](https://platformio.org/) project. `pio run -e ipstube_ha` builds the
recommended IPSTube firmware, and `pio run -e ipstube_ha -t buildfs` its file system image,
including the web UI from `web/` (needs Node.js). Every pull request is built for all clocks in
CI, and any compiler warning fails the build. See [CONTRIBUTING.md](CONTRIBUTING.md) for the
checks and how to send a change.

## Credits

* **[EleksTubeIPS](https://github.com/judge2005/EleksTubeIPS)** by Paul Andrews (judge2005). HA Tubes
  started as a fork of it and keeps its clock, weather, LED, screen-saver, file and MQTT features.
  Thank you! Its MIT licence and copyright notice are kept in [LICENSE](LICENSE).
* EleksMaker, who made the original EleksTube IPS clock and its software.
* The people in
  [this reddit discussion](https://www.reddit.com/r/arduino/comments/mq5td9/hacking_the_elekstube_ips_clock_anyone_tried_it/),
  whose work the original firmware built on.
* Icons from [Material Design Icons](https://pictogrammers.com/library/mdi/).

HA Tubes is not affiliated with EleksMaker, IPSTube or the original project.

## License

[MIT](LICENSE)
