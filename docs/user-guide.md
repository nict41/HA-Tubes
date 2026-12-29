# User Guide

How to set up and use a clock running [HA Tubes](https://github.com/nict41/HA-Tubes), which is based on [EleksTubeIPS](https://github.com/judge2005/EleksTubeIPS). To install it, use the [web installer](https://nict41.github.io/HA-Tubes/) (see the [README](../README.md#install-the-firmware)); the original project's [Installation](https://github.com/judge2005/EleksTubeIPS/wiki/Installation) page covers backing up the clock's original firmware.

This guide is written for the recommended build, **IPSTube, Home Assistant only**, on an IPSTube whose screens come from the [Tube Display](https://github.com/nict41/nict41-s-HA-Apps/tree/main/tube_display) Home Assistant app. What only the standard builds have, mostly the clock's own weather and the four-button clocks, is marked *standard builds*. See [The Home Assistant-only build](#the-home-assistant-only-build) for the differences.

With Tube Display, from day to day you won't need most of the web UI: the app switches the clock to Panels, sets its brightness from its Brightness card, and offers firmware updates in Home Assistant. You'll mostly use [Connecting to Wi-Fi](#connecting-to-wi-fi), the [MQTT](#mqtt-and-home-assistant) page once, and maybe [Display On](#clock) hours, [LEDs](#leds) and the [Screen Saver](#screen-saver).

* [Connecting to Wi-Fi](#connecting-to-wi-fi)
* [Status messages](#status-messages)
* [The Home Assistant-only build](#the-home-assistant-only-build)
* [The web UI](#the-web-ui): [Clock](#clock), [Panels](#panels-page), [LEDs](#leds), [Files](#files), [Screen Saver](#screen-saver), [MQTT](#mqtt-and-home-assistant), [Network](#network), [Info](#info), [About](#about), [Weather](#weather) (standard builds)
* [Clock buttons](#clock-buttons)
* [Showing your own text](#showing-your-own-text)
* [Showing pictures from Home Assistant (panels)](#showing-pictures-from-home-assistant-panels)
* [Animated GIFs](#animated-gifs)
* [Uploading files over MQTT](#uploading-files-over-mqtt)
* [Updating over Wi-Fi](#updating-over-wi-fi)
* [Troubleshooting](#troubleshooting)
* [HTTP and MQTT reference](api.md), for your own scripts

## Connecting to Wi-Fi

After installing, the web installer may offer to connect the clock to your Wi-Fi network. Otherwise, if the clock can't join a network when it starts, it opens its own access point:

1. The bottom of the displays takes turns showing the access point's **WiFi network** name, such as `HATubesB2C3`, and its **WiFi password**. If the clock tried to join a network and couldn't, it also shows why, as a **WiFi problem**.
2. Join that network from your phone or computer, using that password. A page from the clock should open by itself. If it doesn't, go to http://192.168.4.1.
3. Choose **Configure WiFi**, choose your network from the list and enter its password. **Scan** refreshes the list. You can change the clock's hostname here too, which you'll need to if you have more than one clock. Then choose **save**.
4. The clock joins your network and shows its IP address for a few seconds. The access point closes 30 seconds later. If the clock can't join, the displays and the **Info** page say why: **Wrong password?**, **Network not found** or **Can't connect**. The access point stays on so you can try again.

The page has other buttons too:

* **Configure Static WiFi** is the same as Configure WiFi, but also gives the clock a fixed IP address. An empty Subnet means 255.255.255.0, and an empty DNS1 means the gateway.
* **Set Clock Time** sets the clock to your phone's or computer's time, for a clock with no internet connection.
* **Configure Clock** opens the [web UI](#the-web-ui) over the access point.
* **Info** says whether the clock has joined a network, or why it can't, and shows details of the clock. **Reset** restarts it.

Each clock makes up its own access point password the first time it starts. The [Network](#network) page shows it and can change it. To move the clock to a different network later, turn on **WiFi AP** on the Network page and follow the steps above.

If the clock loses its network while it's running, it keeps trying to rejoin, but doesn't open its access point by itself. So if it can't get back on, for example because your router's password changed, unplug it and plug it back in. It opens the access point when it finds it can't join.

## Status messages

Messages appear for a few seconds at the bottom of the displays, mostly while the clock starts:

| Message | Meaning |
|---|---|
| setup... | The clock is starting. |
| Connecting... | It's joining your Wi-Fi network. |
| WiFi network and WiFi password | The access point is on, see [Connecting to Wi-Fi](#connecting-to-wi-fi). |
| WiFi problem | The access point is on, and this is why the clock can't join a network: Wrong password?, Network not found or Can't connect. |
| An IP address, such as 192.168.1.50 | It has joined your Wi-Fi network at that address. |
| AP Destroyed... | The access point has closed. |
| NTP time received... | It has set its time from the time server. |
| Not enough space! | There isn't room for the clock face (or, in the standard builds, weather icons or slide show) it was changing to, so it kept the one it had. See [Files](#files). |
| Not enough memory! | The clock was too busy serving web pages to load the clock face (or weather icons or slide show) it was changing to, so it kept the one it had. Wait a minute and try again. |
| Couldn't unpack! | The clock face (or weather icons or slide show) it was changing to couldn't be loaded, so it's showing the one before. The [Files](#files) page says why. |

## The Home Assistant-only build

The **IPSTube, Home Assistant only** build (`firmware-ipstube_ha-*.bin`) is the recommended one, and the one the web installer chooses for you. It's for an IPSTube whose screens come from Home Assistant, for example from the Tube Display app. It's the standard IPSTube firmware (`firmware-ipstube-*.bin`) with three things left out, so the clock has more memory free for pictures, GIFs and transitions:

* **No weather of its own.** Home Assistant has the weather, so the clock doesn't fetch it from OpenWeatherMap. That leaves out the [Weather](#weather) page, the Weather display and the Four + Weather choice on the [Clock](#clock) page (and the weather from Cycle Time, Date), the weather icons on the [Files](#files) page, and the weather entities in Home Assistant, which are removed from Home Assistant if an earlier build made them. The weather code isn't in this build at all. The weather icons that come with the file system (about 100 KB) are deleted each time the clock starts, which leaves that much more room for [GIFs](#animated-gifs); the weather settings are kept, for a switch back to a standard build. A display or number of digits that showed the weather falls back to Time or Six, and so does `2` sent to `clock/<id>/set/display`.
* **No slide show.** Tube Display shows your pictures instead, from its picture library. That leaves out Slide Show and Four + Picture on the [Clock](#clock) page, Slide Show on the [Files](#files) page and the Slide Show entity in Home Assistant (removed if an earlier build made it). A display or number of digits that showed the slide show falls back to Time or Six, and so does `3` sent to `clock/<id>/set/display`. The slide show pictures that come with the file system (about 0.5 MB) are deleted each time the clock starts, which leaves that much more room for [GIFs](#animated-gifs).
* **One web UI browser at a time.** Each open web UI keeps a queue of messages in the clock's memory, so when a second browser or tab opens the web UI, the oldest one is disconnected. Reload it to use it there again.

Everything else is the same as the IPSTube build: the time and date, LEDs, the screen saver, clock faces, panels, GIFs and Wi-Fi updates. Both builds use the same file system, and you can switch between them with a normal Wi-Fi update of the firmware file; settings are kept. Choose the standard build only for an IPSTube used without Home Assistant, to show the clock's own weather forecast and slide shows. The other clocks (EleksTube, Si Hai, NovelLife SE, PunkCyber) have standard builds only, and can't update over Wi-Fi.

## The web UI

Go to your clock's hostname followed by `.local`: http://ipstube.local on an IPSTube, http://elekstubeips.local on an EleksTube IPS, unless you changed it. If that doesn't work on your phone or computer, use the IP address the clock shows when it joins your Wi-Fi network. To see it again, unplug the clock and plug it back in. If the web UI has a login, set on the [Network](#network) page, your browser asks for it.

<img src="ui/clock.webp" alt="The Clock page in the light theme" width="360"> <img src="ui/clock-dark.webp" alt="The Clock page in the dark theme" width="360">

At the top of every page:

* The menu button, on the left, goes to the other pages.
* The **i** button opens the part of this guide for that page.
* The moon or sun button switches between the light and dark themes. Until you use it, the web UI follows your phone's or computer's light or dark setting. After that, the browser remembers your choice.

<img src="ui/menu.webp" alt="The menu" width="360">

The menu groups the pages: **Display** ([Clock](#clock), [Panels](#panels-page), [Screen Saver](#screen-saver), [LEDs](#leds)), **Content** ([Files](#files), and [Weather](#weather) in the standard builds), **Connections** ([Network](#network), [MQTT](#mqtt-and-home-assistant)) and **System** ([Info](#info), [About](#about)).

There's no Save button. A change takes effect on the clock straight away, and the clock saves it within a minute, so it's kept when the clock restarts. Changes made with the clock's buttons or from Home Assistant appear in the web UI as they happen.

## Clock

<img src="ui/clock.webp" alt="The Clock page" width="400">

* **Display** chooses what the clock shows: the **Time**, the **Date** or **Panels**, pictures streamed to the displays over HTTP, see [Showing pictures from Home Assistant (panels)](#showing-pictures-from-home-assistant-panels). Tube Display sets it to Panels while it shows screens, and to Time for its `clock` rotation entry and while it's paused. The standard builds also have the **Weather** forecast and a **Slide Show** of pictures. The clock's button switches between the time and the date. While Panels is showing, the button asks Home Assistant's Tube Display app for its next screen instead, see [Clock buttons](#clock-buttons).
* **Cycle Time, Date** shows each of the time and the date for this many seconds, then moves on to the next. 0 turns it off. In the standard builds it's **Cycle Time, Date, Weather** and includes the weather, unless there's no OpenWeatherMap API key.
* **Number of Digits**, **12/24 Hour** and **Leading Zero** are shown when Display is Time:
  * **Six** shows hours, minutes and seconds.
  * **Four AM/PM** shows hours and minutes, a flashing colon, and AM or PM on the last display in 12-hour time.
  * **Four + Weather** (standard builds) shows today's forecast on the last display instead.
  * **Four + Picture** (standard builds) shows a picture from the slide show on the last display instead, changing every 10 seconds.
  * **Four + Panel** shows a picture streamed over HTTP on the last display instead, see [Showing pictures from Home Assistant (panels)](#showing-pictures-from-home-assistant-panels).
  * **Leading Zero** shows a 0 before single-digit hours, such as 09:30 rather than 9:30.
* **Date Format** is shown when Display is Date: DD-MM-YY, MM-DD-YY or YY-MM-DD.
* **Display On** sets the hours the displays are on. Drag the two handles. In "7 - 23", the displays come on at 7:00 and go off at 23:00. If the two numbers are the same, the displays are always on.
* **Off State** chooses what the displays do outside those hours: **Blank** turns them off, **Dim** carries on showing the same things more dimly, still cycling through the time and date if Cycle Time, Date is set, and **Matrix** shows the digital rain animation, in the colours set on the [Screen Saver](#screen-saver) page.
* **Brightness** sets how bright the displays are, from 10 to 255. If Tube Display's Brightness card is on, the app sets it as the sun rises and sets, so a change here lasts until its next adjustment.
* **Timezone Definition** tells the clock its offset from UTC and when daylight saving time starts and ends. Find your area in [this list](https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv) and copy the text from its second column, without the quotes, such as `EST5EDT,M3.2.0,M11.1.0` for America/New_York.

## Panels page

<img src="ui/panels.webp" alt="The Panels page" width="400">

Explains panels and shows their live status: which tubes are panel tubes, and which are still waiting for a picture (after a restart, the screen saver or a status message, until Home Assistant sends it again). Below that: the firmware version, the picture formats and transitions it takes, how big a screen it can hold right now (less while GIFs play) and how long the last screen took to draw. **Refresh** checks again.

**Test pattern** draws a pattern on every panel tube, made by the clock itself, so you can check the tubes and try the transitions without Home Assistant: **Show** (straight away), **Wipe**, **Wipe from the centre**, **Cascade** or **Flip**. Each tube's pattern is different, with blocks at the bottom counting its number, and every press swaps between two looks so the transition shows. It stays for three seconds, then the tubes ask Home Assistant for their pictures again. Panels are turned on with **Display** set to **Panels**, or **Number of Digits** set to **Four + Panel**, on the [Clock](#clock) page. See [Showing pictures from Home Assistant (panels)](#showing-pictures-from-home-assistant-panels) for sending pictures.

## LEDs

<img src="ui/leds.webp" alt="The LEDs page" width="400">

The LEDs light the displays from below.

* **Backlight Pattern**:
  * **Dark** turns them off.
  * **Constant** is one steady colour.
  * **Rainbow** moves every colour across the LEDs.
  * **Pulse** and **Breath** fade one colour up and down, Breath more smoothly.
  * **Aurora** is like Rainbow, with a choice of how different neighbouring LEDs' colours are.
* **Speed**, from 1 to 20, is for every pattern except Dark and Constant.
* **Colors Per Led**, from 1 to 10, is for Aurora. Higher numbers make neighbouring LEDs' colours more different.
* **Hue**, **Saturation** and **Brightness** set the colour, or use the colour picker below them. Rainbow and Aurora use every hue, so they don't show Hue.

### LED notifications

Home Assistant can light the LEDs for a while as a notification, over whatever pattern they show (even **Dark**, or when the LEDs are off for the night), and then they go back to it. Publish to `clock/<id>/set/led_notify`, without the retain flag:

```text
<effect> #rrggbb [seconds] [brightness]
```

* **effect** is `solid`, `flash` (on and off twice a second) or `pulse` (fades up and down every 1.5 seconds).
* **#rrggbb** is the colour, e.g. `#ff0000` for red.
* **seconds** is how long, 10 if left out, at most 600.
* **brightness**, 0 to 255, is 255 if left out. The clock's own brightness applies on top, so a notification is dimmer at night like everything else.

`stop` (or `off`, or an empty message) ends a notification early, and a new one replaces the one showing. For example, in a Home Assistant automation:

```yaml
action: mqtt.publish
data:
  topic: clock/<id>/set/led_notify
  payload: "flash #ff8800 30"
```

## Files

<img src="ui/files.webp" alt="The Files page" width="400">

The clock's images come in sets, each in a `.tar.gz` file: clock faces, and in the standard builds weather icons and slide shows.

* The standard builds have **Clock Faces**, **Weather Icons** and **Slide Show** at the top to choose which list to show. The one in use is highlighted.
* Tap a name to use it. Changing takes a few seconds while the clock unpacks the images, and the displays show its progress.
* **Upload** adds a set from your phone or computer. One with the same name as a set already on the clock replaces it.
* The trash button deletes a set. You can't delete the one in use.
* **Free space** shows how much room is left for more.

The set in use in each list is also kept unpacked, which takes more room than its file. For example, in the standard builds the maxclassic weather icons take about 450 KB unpacked, and monochrome about 8 KB. If there isn't room for the set you tap, the clock keeps the one it had, and the Files page says so. Delete sets you don't use, then try again; in the standard builds, smaller weather icons or the blank slide show also free room. GIFs for panels share the same space, see [Animated GIFs](#animated-gifs). If it says the clock was too busy, it was short of memory while serving web pages, so wait a minute and try again.

You can also choose sets with the [clock's buttons](#clock-buttons), and upload and delete them over MQTT, see [Uploading files over MQTT](#uploading-files-over-mqtt).

More clock faces are in [more_faces](../more_faces) and at [Spider19996/Tube-Clock-Faces](https://github.com/Spider19996/Tube-Clock-Faces), and more weather icons for the standard builds in [weather_icons](../weather_icons). The standard builds come with two slide shows, anime_female and blank. To make your own sets, see [Image Collections](https://github.com/judge2005/EleksTubeIPS/wiki/Image-Collections) in the upstream wiki.

## Screen Saver

<img src="ui/screen-saver.webp" alt="The Screen Saver page" width="400">

The screen saver starts when nobody has used the clock for a while. Any button on the clock, or any change in the web UI, stops it. To start it straight away, press the clock's power button.

* **Delay** is how many minutes it waits, from 1 to 120. 0 turns the screen saver off.
* **Off State** chooses the screen saver: **Blank** turns the displays off, but not the LEDs, and **Matrix** shows a digital rain animation like the one in The Matrix.
* **Animation Speed**, **Hue Cycling**, **Hue Cycle Time** and **Colors** set up the Matrix animation, here and when the Clock page's Off State is Matrix. Hue Cycling moves the animation's colour through every hue, taking Hue Cycle Time seconds for each round.

<img src="matrix.jpg" alt="A clock showing the Matrix screen saver" width="400">

## MQTT and Home Assistant

<img src="ui/mqtt.webp" alt="The MQTT page" width="400">

Connect the clock to an MQTT broker, such as Home Assistant's Mosquitto broker app, to control it from Home Assistant or your own scripts.

* **Broker IP Address** and **Broker Port**: the broker's address, and its port, usually 1883.
* **User** and **Password**: the broker's login, if it has one. Once the password is set, the web UI shows dots instead of it. To change it, type the new one over them.

If Home Assistant's MQTT integration uses the same broker, the clock appears in Home Assistant by itself, with almost every setting in the web UI. Everyday ones are listed under Controls, and set-and-forget ones under Configuration.

<img src="ha_controls.png" alt="The clock's Controls in Home Assistant" width="380"> <img src="ha_configuration.png" alt="The clock's Configuration in Home Assistant" width="380">

Topics start with `clock/<id>`, where `<id>` is the clock's **MQTT ID** from the [Info](#info) page, such as `A1B2C3ipstube`. It doesn't change when you change the hostname.

| Topic | Payload |
|---|---|
| `clock/<id>/set/brightness` | 10 to 255 |
| `clock/<id>/set/display` | 0 for the time, 1 the date, 4 panels (2 is the weather and 3 the slide show, in the standard builds) |
| `clock/<id>/set/screen_saver` | `ON` or `OFF` |
| `clock/<id>/set/screens` | `ON` or `OFF`. The **Screens** switch: `OFF` turns the displays off (the LEDs carry on), whatever the display hours say. A button press wakes them for 10 seconds. It isn't saved, so the clock always starts with the screens on. Don't set the retain flag. |
| `clock/<id>/set/custom` | Up to six characters to show instead of the time, see [Showing your own text](#showing-your-own-text) |
| `clock/<id>/set/backlight_state` | `ON` or `OFF` |
| `clock/<id>/set/backlight_hs` | Hue from 0 to 360 and saturation from 0 to 100, such as `240,100` |
| `clock/<id>/set/backlight_brightness` | 0 to 255 |
| `clock/<id>/set/restart` | Anything. Restarts the clock. Don't set the retain flag. |
| `clock/<id>/set/ota_install` | `install`: download and install the firmware named on `clock/<id>/ota/latest`, see [Updating over Wi-Fi](#updating-over-wi-fi). Don't set the retain flag. |

IPSTube clocks have the same three topics for the underlight, such as `clock/<id>/set/underlight_hs`, though it's turned on and off together with the backlight. Every other setting has a topic too, listed in the [HTTP and MQTT reference](api.md#settings-over-mqtt).

The clock publishes its state on `clock/<id>/volatile/state` (brightness, display, screen saver, screens, backlight, custom text and the panel tubes, `panel_tubes` and `panels_needed`, see [Showing pictures from Home Assistant (panels)](#showing-pictures-from-home-assistant-panels)) and `clock/<id>/persistent/state` (the settings, without passwords or the API key), and `online` or `offline` on `clock/<id>/availability`.

It also publishes:

* `clock/<id>/ota/state` (retained): the installed and latest firmware versions and update progress, for Home Assistant's **Firmware** update entity, see [Updating over Wi-Fi](#updating-over-wi-fi).
* `clock/<id>/button` = `next` (not retained) when the button is pressed while panels are showing. The Tube Display app listens for it to show its next screen; your own automations can too.

Besides the settings, Home Assistant gets a **Firmware** update entity (under Configuration) and a **Restart** button. The two pictures above are from the original firmware, so they don't show the Firmware entity or the Panels options.

The [Tube Display](https://github.com/nict41/nict41-s-HA-Apps/tree/main/tube_display) app can do this for you: its **Brightness** card sets a day and a night brightness and follows the sun between them (turn off any automation of your own that sets the brightness, or the two will fight). Without the app, an automation can follow the sun with the clock's brightness: full brightness in daylight, fading to the lowest as the sun goes down:

```yaml
- alias: Clock brightness follows the sun
  mode: restart
  triggers:
    - trigger: state
      entity_id: sun.sun
      attribute: elevation
  actions:
    - variables:
        elevation: "{{ state_attr('sun.sun', 'elevation') | float(0) }}"
        # 0 at 6° below the horizon (dusk) or lower, 1 at 3° above or higher
        daylight: "{{ [0, [1, (elevation + 6) / 9] | min] | max }}"
    - action: number.set_value
      target:
        entity_id: number.ips_clock_brightness
      data:
        value: "{{ (10 + 245 * daylight) | round(0) | int }}"
```

## Network

<img src="ui/network.webp" alt="The Network page" width="400">

* **Hostname** is the clock's name on your network, so the web UI is at http://*hostname*.local. Give each clock its own. It can have letters, digits and hyphens, without a hyphen at either end. The clock restarts when you change it.
* **Time Server** is where the clock gets the time, by name or IP address, such as a server on your own network. The default is pool.ntp.org.
* **Web UI User** and **Web UI Password** set a login for the web UI. Set both and the clock asks for them before every page, upload and `/custom` request. Clear either one to turn the login off. The user can have letters, digits and `. _ - @`, and the password letters, digits, spaces and punctuation, without accents. Setting or changing the login disconnects any web UI that's open, so reload it and log in. If you forget the login, start the clock where it can't join your Wi-Fi, connect to its access point, choose **Configure Clock** and change it here, since the clock doesn't ask for it over its access point.
* **WiFi AP Password** is the access point's password. Type your own, at least 8 characters, or clear it for a new random one. A new password is used the next time the access point starts.
* **WiFi AP** turns the access point on or off, for example to move the clock to a different network, see [Connecting to Wi-Fi](#connecting-to-wi-fi). If the clock is on your network, the access point closes by itself once nobody has been on it for 10 minutes.

## Info

<img src="ui/info.webp" alt="The Info page" width="400">

Details of the clock, mostly for troubleshooting:

* **Software Rev** is the firmware version.
* **IP Address**, **MAC Address** and **Connected To**, the Wi-Fi network the clock is on.
* **Access Point** is the name of the clock's access point.
* **MQTT ID** is what the clock's MQTT topics and Home Assistant entities are named after.
* The **Heap** rows show how much memory is free, and the **Sketch** and **File System** rows how much flash.
* **Uptime** is how long since the clock last started.
* **Last Sync Time** is when the clock last got the time from the time server, and **Sync Failed Msg** and **Sync Failed Count** say why and how often that failed.
* **Firmware update**, at the bottom: pick a `firmware-*.bin` file and press **Update** to install it over Wi-Fi, or a `littlefs*.bin` file to update the file system image. See [Updating over Wi-Fi](#updating-over-wi-fi).

## About

<img src="ui/about.webp" alt="The About page" width="400">

The firmware version, what HA Tubes does, links to the project, this guide and the Tube Display app, and the credits: HA Tubes is based on [EleksTubeIPS](https://github.com/judge2005/EleksTubeIPS) by Paul Andrews.

## Weather

*Standard builds only.* The [Home Assistant-only build](#the-home-assistant-only-build) has no weather of its own, and no Weather page: Home Assistant has the weather, and Tube Display can show it on the tubes.

<img src="ui/weather.webp" alt="The Weather page" width="400">

The forecast comes from [OpenWeatherMap](https://openweathermap.org/), and a free account is enough. The clock fetches it every 15 minutes.

* **OpenWeatherMap API Key**: create an account and an API key, and paste it here. Once it's set, the web UI shows dots instead of the key. To change it, type the new one over them.
* **Latitude** and **Longitude** are where the forecast is for, in degrees, such as 40.7128 and -74.0060 for New York. Map apps show them, for example when you right-click a place in Google Maps.
* **Units**: **Imperial** for °F, or **Metric** for °C.
* **Get Weather** fetches the forecast now. The displays take a few seconds to redraw.
* **Foreground Color** is the colour of monochrome weather icons, such as the monochrome set, so you can match them to your clock face. Coloured icon sets ignore it.

<img src="weather_display.jpg" alt="A clock showing the weather forecast" width="400">

## Clock buttons

The IPSTube has one button, power. When the screen saver is running, pressing it stops the screen saver, and does nothing else.

**While panels are showing** (Display set to Panels), pressing the button doesn't change the display mode. Instead the clock publishes `next` on `clock/<id>/button`, and the [Tube Display](https://github.com/nict41/nict41-s-HA-Apps/tree/main/tube_display) app shows its next screen:

* With the app's **Cycle automatically** on, the press skips to the next screen and the rotation carries on from there.
* With it off, screens only change when you press the button, and the clock's own time display (the `clock` rotation entry) is skipped, since the button can't bring the panels back from it. To go back to the time, set the app's **Tube Display Screen** select in Home Assistant to **Clock**.

If the clock isn't connected to MQTT, the button falls back to switching display modes as usual.

Otherwise:

* Press it to switch between the time and the date (and the weather and the slide show in the standard build).
* Hold it to turn the displays off, until you hold it again or until the next time Display On turns them on. Outside the Display On hours, hold it to turn them back on, or press it to show them for 10 seconds.

### Four-button clocks (standard builds)

EleksTube and PCBWay PunkCyber clocks have four buttons: left, right, mode and power. The Si Hai has the same four. The firmware doesn't use the NovelLife SE's buttons.

When the screen saver is running, pressing any button stops it, and does nothing else.

When the displays are on:

* Press power to start the screen saver.
* Hold power to turn the displays off, until you hold it again or until the next time Display On turns them on.
* Press mode to switch between the time, the date, the weather and the slide show. While panels are showing, mode works like the IPSTube's button above.
* Hold mode for a menu of clock faces, or of weather icons or slide shows when they're showing. Press left and right to move up and down the list, press mode to choose, or hold mode to close the menu without changing anything.

<img src="menu.jpg" alt="The clock face menu on the clock's displays" width="400">

When the displays are off for the night (outside the Display On hours):

* Press any button to show the displays for 10 seconds.
* Hold power to turn the displays back on, until you hold it again or until the next time Display On turns them off.

## Showing your own text

The clock can show up to six characters instead of the time, one on each display, drawn with the clock face's images: digits, `:`, `a` for AM, `p` for PM, and a space or `_` for a blank display. Anything else shows as a blank. Send `clear`, or nothing, to go back to the time.

Over HTTP, for example with curl:

```bash
curl -d value=12:34 http://<clock>/custom
curl -d value=clear http://<clock>/custom
```

`curl http://<clock>/custom` replies with the text being shown. If the web UI has a login, add `--digest -u <user>:<password>`. Over MQTT, publish the text to `clock/<id>/set/custom`, see [MQTT and Home Assistant](#mqtt-and-home-assistant).

## Showing pictures from Home Assistant (panels)

With **Display** set to **Panels**, all six displays show pictures streamed to the clock over HTTP instead of the time. With **Number of Digits** set to **Four + Panel** while Display is Time, only the last display does, and the other four show the time as usual. The clock's button skips Panels, so choose it in the web UI or over MQTT (`clock/<id>/set/display` with 4).

The easy way to use panels is the **[Tube Display](https://github.com/nict41/nict41-s-HA-Apps/tree/main/tube_display)** Home Assistant app. It switches the clock to Panels for you and draws screens from your Home Assistant states: rings, big numbers, text, icons, pictures and camera images. It rotates through them, or steps through them with the clock's button, and has a visual editor in the Home Assistant sidebar. See the [README](../README.md#connect-it-to-home-assistant) to install it. To send pictures from a script of your own, see the [HTTP and MQTT reference](api.md#panels).

Pictures are never stored on the clock, so a tube goes black after a restart or the screen saver until its picture is sent again. Tube Display does that by itself.

## Animated GIFs

The clock can store GIFs and play them on up to two tubes by itself, so an animation uses no Wi-Fi while it plays. In Tube Display, add a tube of the `gif` type and pick a GIF from the picture library. A GIF can be at most 135x240 pixels and 600 KB.

To upload and play GIFs from a script, see the [HTTP and MQTT reference](api.md#animated-gifs).

## Uploading files over MQTT

Clock faces can be uploaded and deleted over MQTT as well as on the [Files](#files) page. See the [HTTP and MQTT reference](api.md#uploading-files-over-mqtt).

## Updating over Wi-Fi

Clocks with 8 MB of flash (the IPSTube ones) have two firmware slots, so they can update themselves over Wi-Fi. Clocks with 4 MB have only one slot and can't; they still update over USB.

Install the firmware once over USB with the **Full** option of the web installer, which puts the two-slot layout on the flash. It keeps the settings and Wi-Fi details, but the file system moves, so it goes back to the built-in clock faces (and weather icons and slide shows): upload any of your own again. After that, updates go over Wi-Fi:

* On the [Info](#info) page, pick a `firmware-*.bin` file under **Firmware update** and press **Update**. The page shows the upload's progress, then that the clock is restarting.
* Or with curl, sending the raw file as the body:

```bash
curl --data-binary @firmware-ipstube_ha-X.bin -H 'Content-Type: application/octet-stream' \
  http://<clock>/update
```

If the web UI has a login, add `--digest -u <user>:<password>`. To update the file system image as well (the web UI pages and the built-in faces and icons), send `littlefs*.bin` with `?target=fs`: `curl --data-binary @littlefs8MB-X.bin -H 'Content-Type: application/octet-stream' 'http://<clock>/update?target=fs'`, or pick that file on the Info page, which sends it there by its name. This replaces uploaded clock faces (and weather icons and slide shows) with the built-in ones; settings are kept. An optional `md5` query argument checks the file, e.g. `http://<clock>/update?md5=<32 hex digits>`. The reply is `200 Updated, restarting`, or the error, such as `501` on a clock with no second slot or `409` when an update is already running.

With Home Assistant, a **Firmware** update entity appears under the clock's Configuration. It offers an update once the broker has a message on `clock/<id>/ota/latest` (retained) with a newer version, and **Install** makes the clock download the file and restart into it.

The [Tube Display](https://github.com/nict41/nict41-s-HA-Apps/tree/main/tube_display) app publishes that message for you: it checks for a new HA Tubes release every 6 hours, downloads the firmware for your build and serves it to the clock. Set its `firmware_variant` option to your build, `ipstube_ha` for **IPSTube, Home Assistant only** (the part after `firmware-` in the file name), and leave `firmware_updates` on.

Without the app, you can publish that message yourself, see [Offering an update over MQTT](api.md#offering-an-update-over-mqtt).

While an update runs, the clock refuses pictures (`503`), and Tube Display 0.6 or later sends nothing until the clock has restarted, whichever way the update was started. With an older Tube Display, stop it while you update (Settings → Apps → Tube Display → Stop) and start it again afterwards: pictures it sends during the upload can make the update fail.

**Rollback.** A firmware installed over Wi-Fi starts out on trial: it only counts as good once it has run for a minute with Wi-Fi. If it crashes or the clock restarts before then, the clock goes back to the firmware it had before on the next start, so a bad update undoes itself. `GET /panel` shows `"firmware_state"`: `pending` while on trial, then `valid` (`unknown` after a USB install, which has no trial). Starting another Wi-Fi update also ends the trial, since updating works.

If an update fails in a way rollback can't catch (the new firmware runs but doesn't connect to Wi-Fi, and the clock is never restarted), restart the clock: it then goes back to the previous firmware. Otherwise, recover over USB as before: the web installer or `esptool.py` writes a slot directly.

## Troubleshooting

**The clock shows an access point name instead of the time.** It can't join your Wi-Fi network. The displays say why, see [Connecting to Wi-Fi](#connecting-to-wi-fi). The clock's Wi-Fi is 2.4 GHz only.

**The web UI doesn't open at `http://ipstube.local`.** Some phones and networks don't support `.local` names. Use the IP address, which the clock shows for a few seconds when it joins the network.

**The time is right but the hour is wrong.** Check **Timezone Definition** on the [Clock](#clock) page.

**The clock doesn't appear in Home Assistant.** Check the broker's address and login on the [MQTT](#mqtt-and-home-assistant) page, and that Home Assistant's MQTT integration uses the same broker.

**The tubes are black.** They may be waiting for pictures. The [Panels](#panels-page) page lists the tubes that still need one: check that the Tube Display app is running. Also check the **Display On** hours and, in Home Assistant, the **Screens** switch.

**The brightness keeps changing.** Something else is setting it too: Tube Display's Brightness card, or an automation of yours. Keep only one.

**Every display shows the same digit after installing.** On a clock sold as an EleksTube IPS V2, install the other EleksTube version with **Upgrade** in the web installer. Your settings are kept.

**You forgot the web UI's login.** See **Web UI User** and **Web UI Password** on the [Network](#network) page.
