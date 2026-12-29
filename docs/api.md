# HTTP and MQTT reference

For controlling a clock from your own scripts. With the
[Tube Display](https://github.com/nict41/nict41-s-HA-Apps/tree/main/tube_display) app you don't
need any of this. To use the clock, see the [User Guide](user-guide.md).

* [Before you start](#before-you-start)
* [Panels](#panels): [one picture](#sending-one-picture), [a whole screen](#sending-a-whole-screen), [status](#reading-the-status), [the example script](#the-example-script)
* [Animated GIFs](#animated-gifs)
* [Settings over MQTT](#settings-over-mqtt)
* [Uploading files over MQTT](#uploading-files-over-mqtt)
* [Offering an update over MQTT](#offering-an-update-over-mqtt)

## Before you start

* `<clock>` is the clock's hostname or IP address. The web UI and this API share port 80, over plain HTTP.
* If the web UI has a login, every request needs it. It uses digest authentication: with curl, add `--digest -u <user>:<password>`. Without a login, anyone on your network can use the API.
* `<id>` is the **MQTT ID** on the clock's [Info](user-guide.md#info) page, for example `A1B2C3ipstube`.

## Panels

The tubes that show pictures are set by the display mode: all six in **Panels** (`4` sent to `clock/<id>/set/display`), or the last one with **Four + Panel**. See [Showing pictures from Home Assistant](user-guide.md#showing-pictures-from-home-assistant-panels).

### Sending one picture

Send a picture to a tube with:

```text
POST http://<clock>/panel?tube=N[&x=X&y=Y&w=W&h=H]
```

* `tube` is the display, 0 to 5 from left to right. Each is 135x240 pixels. Without `x`, `y`, `w` and `h`, the whole tube is replaced.
* The body is the raw pixels: RGB565, big-endian (high byte first), row by row, so exactly `w*h*2` bytes. For a whole tube, 135*240*2 = 64800 bytes.
* Or a compressed picture, much quicker over Wi-Fi (the clock receives about 300 KB a second, so a raw tube takes about 0.2 s):
  * `&format=qoi`: a [QOI](https://qoiformat.org/) image of exactly `w` x `h` pixels. Lossless and decoded as it arrives, so it needs no extra memory. A typical dashboard tube is 1 to 3 KB instead of 64.8 KB.
  * `&format=jpeg`: a baseline JPEG of exactly `w` x `h` pixels, at most 48 KB, decoded by the ESP32's built-in decoder once all of it has arrived. Best for photos and camera pictures; it's refused with `503` when the clock hasn't the memory free at that moment, so send raw or QOI then.

The reply is `200 ok`, `400` if the arguments or the body length are wrong, `409` if that tube isn't a panel tube in the current mode, `413` if a JPEG is over 48 KB, or `503` if another picture is being sent or the firmware is being updated. If the web UI has a login, the request needs it too, like any other page: add `--digest -u <user>:<password>` with curl.

### Sending a whole screen

Several pictures can go in one request, which is quicker than one request each (a whole screen of six tubes is drawn in about 150 ms), and the clock can play a transition with them:

```text
POST http://<clock>/panel/batch[?transition=wipe&duration=500&order=0,1,2,3,4,5]
POST http://<clock>/panel/batch?transition=cascade&gap=90&order=2,3,1,4,0,5
POST http://<clock>/panel/batch?transition=flip&duration=450&gap=80
```

The body is a run of records, each a 14-byte header and then the picture. The header's numbers are little-endian: `tube` (1 byte), `format` (1 byte: 0 for raw RGB565, 1 for QOI, 2 for JPEG), `x`, `y`, `w`, `h` (2 bytes each) and the picture's length in bytes (4 bytes). Each picture is exactly what `POST /panel` takes for that rectangle in that format.

The clock keeps the whole batch in memory as it arrives and draws it once it's all there, on a task of its own, so the reply comes as soon as the body is in. (Decoding on the web server's task while the body arrives would lose packets, which stalls the upload for half a second or more.) `batch_buffer` in `GET /panel` is the largest batch it can hold right now: 64.8 KB, in the display buffer the clock faces use, which is idle while the tubes show panels, so a batch takes no extra memory. While GIFs play they use that buffer, and a batch then comes from the heap: at most 24 KB, and only while enough heap stays free. If the clock is using the display buffer itself for a moment, for example blanking the tubes after a brightness change, a batch is answered `503` with an `X-Retry-After-Ms` header, rather than taking up heap. A bigger batch is answered `413`. Then send it in smaller pieces, or the pictures one by one; a batch of at most 4 KB is still taken, drawn as it arrives, but without JPEG or a transition.

Transitions are played by the clock at the displays' own speed, with exact timing:

* `transition=wipe`: the tubes are drawn from the top down, each starting a little after the one before it in `order`, and the whole wipe takes `duration` ms (500 if left out).
* `transition=cascade`: the tubes are drawn one after another in `order`, `gap` ms apart (90 if left out).
* `transition=flip`: each tube flips like a split-flap display, over `duration` ms (500 if left out), starting `gap` ms after the one before it in `order` (90 if left out). The old top half folds down onto the hinge across the middle, darkening as it goes and uncovering the new top half, then the new bottom half folds down over the old one. To fold the old picture the clock keeps the top half of each tube's last QOI picture, compressed, in memory nothing else uses (`flip_memory` in `GET /panel`, 5 KB a tube, plenty for a dashboard tube). A tube whose old picture it hasn't got uncovers its new top half behind a dark edge instead: after a restart or a status message, after a GIF, a JPEG or raw picture, a part-tube update, or a top half bigger than 5 KB (a photo). Six tubes flipping at once are less smooth than a few at a time, so keep `gap` at least a sixth of `duration`.
* `order` is the tubes in the order they change, for example `5,4,3,2,1,0` from the right or `2,3,1,4,0,5` from the centre. Without it, tubes 0 to 5.

Only whole-tube records of the tubes in `order` take part in a transition; anything else in the batch is drawn first. A JPEG can't be drawn a strip at a time, so in a wipe or a flip a JPEG tube appears whole when its turn comes.

`POST http://<clock>/panel/test` takes the same `transition`, `duration`, `gap` and `order` and draws the test pattern of the [Panels page](user-guide.md#panels-page) instead of pictures, for trying transitions. While a batch is being drawn, `GET /panel` says `"drawing":true`, and another `POST /panel` or `/panel/batch` is answered `503` with an `X-Retry-After-Ms` header saying when to try again. Add `interrupt=1` to a batch that replaces the one being drawn, for example the next screen after a button press: the clock stops the old one at once, marks the tubes it didn't finish as `needed`, and answers `503` with a short `X-Retry-After-Ms`. `last_draw_ms` is how long the last batch took to draw, and `last_flip` how many tubes of the last flip folded their old picture (`folded`) and how many frames it drew in all (`frames`).

### Reading the status

`GET http://<clock>/panel` replies which tubes are panel tubes and which of them still need a picture:

```json
{"tubes":[0,1,2,3,4,5],"needed":[2],"playing":[],"width":135,"height":240,
 "formats":["rgb565","qoi","jpeg"],"batch":true,"batch_buffer":64802,"transitions":["wipe","cascade","flip"],
 "flip_memory":30720,"last_flip":{"folded":6,"frames":88},"drawing":false,"last_draw_ms":150,"gif":true,
 "gif_free":1820000,"rollback":true,"firmware_state":"valid","firmware":"2.7.0"}
```

`formats`, `batch`, `transitions` and `gif` say what this firmware accepts (older firmware leaves them out), `playing` lists the tubes playing a GIF, and `gif_free` is the space left for GIFs.

Pictures are never stored, so after the screen saver, a restart or switching modes, a tube goes black and is listed in `needed` until a picture is sent to it again. When the picture on the tube is still right but has to be drawn again (the brightness changed, a status message over it went away, or the display was set to Panels again), the tube keeps showing it and is only listed in `needed`, so the new picture replaces it without going black first. Over MQTT, the same two lists are `panel_tubes` and `panels_needed` in `clock/<id>/volatile/state`, as numbers with bit 0 for the leftmost tube, so Home Assistant can watch `panels_needed` and send the pictures again.

### The example script

[tools/send_panel.py](../tools/send_panel.py) needs Python 3 with Pillow and requests:

```bash
python3 tools/send_panel.py <clock-host> picture.jpg --tube 0
python3 tools/send_panel.py <clock-host> panorama.jpg --strip
python3 tools/send_panel.py <clock-host> panorama.jpg --strip --transition wipe --order 2,3,1,4,0,5 --duration 700
python3 tools/send_panel.py <clock-host> picture.jpg --tube 0 --format jpeg
python3 tools/send_panel.py <clock-host> picture.jpg --tube 0 --user <user> --password <password>
python3 tools/send_panel.py <clock-host> --test-pattern flip --duration 450 --gap 80
python3 tools/send_panel.py <clock-host> --status
```

`--tube N` resizes and crops the image to fill the tube, and sends it there. `--strip` crops the image to fill all six tubes side by side (810x240) and splits it into six: on a clock that takes batches they go in one request, and `--transition`, `--duration`, `--gap` and `--order` have the clock play a transition with them; otherwise they go to tubes 0 to 5 one after another. `--format` is `raw`, `qoi` or `jpeg`; by default QOI when the clock takes it, and JPEG for a strip too big to hold as QOI (photos). `--test-pattern` draws the clock's own test pattern. `--status` prints the `GET /panel` reply.

## Animated GIFs

GIFs can be stored on the clock and played on panel tubes by the clock itself, so an animation costs no Wi-Fi traffic while it plays. Up to two tubes play at once, each GIF at its own frame rate (at most 50 frames a second).

```text
GET    http://<clock>/gif                                   list: {"files":[{"name","size"}],"free":bytes}
POST   http://<clock>/gif?name=rain.gif                     body = the GIF file, Content-Type: application/octet-stream
DELETE http://<clock>/gif?name=rain.gif                     (or POST /gif/delete?name=rain.gif)
POST   http://<clock>/gif/play?tube=2&name=rain.gif[&x=X&y=Y][&loop=0][&bg=RRGGBB]
POST   http://<clock>/gif/stop[?tube=2]                     the last frame stays; no tube = all
```

* A GIF can be at most 135x240 and 600 KB, and 300 KB of the clock's storage is always kept free for its faces and icons. Names are letters, digits, `.`, `_` and `-`, ending in `.gif`.
* `play` centres the GIF on the tube unless `x`/`y` are given, clears the tube to `bg` first (default black), and loops unless `loop=0`. Transparent pixels show what was there before.
* Sending a picture to a tube with `/panel` stops its GIF. Leaving panel mode, the screen saver and a firmware update stop them all.
* `play` answers `503` if two GIFs already play, `409` if the tube isn't a panel tube, `404` for an unknown file.
* The GIFs' decoders use the 64 KB display buffer that the clock's own faces use, which is free while the tubes show panels, so playing GIFs takes no extra memory.

## Settings over MQTT

Publish to `clock/<id>/set/<item>`. The everyday topics, such as brightness, display and the LED notification, are in the [User Guide](user-guide.md#mqtt-and-home-assistant). These are the rest:

| Item | Setting | Payload |
|---|---|---|
| `led_pattern` | LED Pattern | 0 Dark, 2 Constant, 3 Rainbow, 4 Pulse, 5 Breath, 6 Aurora |
| `led_hue` | LED Hue | 0 to 255 |
| `led_saturation` | LED Saturation | 0 to 255 |
| `led_value` | LED Brightness | 0 to 255 |
| `breath_per_min` | LED Speed | 1 to 20 |
| `hue_per_led` | LED Colors Per LED | 1 to 10 |
| `screen_saver_delay` | Screen Saver Delay | 0 to 120 |
| `matrix_hue` | Matrix Hue | 0 to 255 |
| `matrix_saturation` | Matrix Saturation | 0 to 255 |
| `matrix_value` | Matrix Brightness | 0 to 255 |
| `matrix_hue_cycling` | Matrix Hue Cycling | `true` or `false` |
| `matrix_hue_cycle_time` | Matrix Hue Cycle Time | 12 to 1200 seconds |
| `matrix_speed` | Matrix Speed | 1 to 50 frames a second |
| `display_on` | Display On Hour | 0 to 24 (hour) |
| `display_off` | Display Off Hour | 0 to 24 (hour) |
| `dimming` | Off Hours Mode | 0 Blank, 1 Dim, 2 Matrix |
| `hour_format` | 12 Hour Clock | `true` or `false` |
| `leading_zero` | Leading Zero | `true` or `false` |
| `four_digit_display` | Number of Digits | 0 Six, 1 Four AM/PM, 4 Four + Panel (2 Four + Weather and 3 Four + Picture in the standard builds) |
| `date_format` | Date Format | 0 DD-MM-YY, 1 MM-DD-YY, 2 YY-MM-DD |
| `display_cycle` | Display Cycle Time | 0 to 240 seconds |
| `weather_hue` | Weather Hue (standard builds) | 0 to 255 |
| `weather_saturation` | Weather Saturation (standard builds) | 0 to 255 |
| `weather_value` | Weather Brightness (standard builds) | 0 to 255 |
| `units` | Weather Units (standard builds) | `imperial` or `metric` |
| `weather_latitude` | Weather Latitude (standard builds) | -90 to 90 degrees |
| `weather_longitude` | Weather Longitude (standard builds) | -180 to 180 degrees |
| `clock_face` | Clock Face | The name of a face on the clock, without `.tar.gz` |
| `weather_icons` | Weather Icons (standard builds) | The name of an icon set |
| `slide_show` | Slide Show (standard builds) | The name of a slide show |

A choice is sent as its number. The current values are on `clock/<id>/persistent/state`.

## Uploading files over MQTT

| Action | Topic | Payload |
|---|---|---|
| Upload | `clock/<id>/files/upload/<set>/<name>` | The `.tar.gz` file |
| Delete | `clock/<id>/files/delete/<set>/<name>` | Anything, or empty |

`<set>` is `faces`, or `weather` or `slides` in the standard builds. `<name>` is the name without `.tar.gz`: up to 25 characters, without `/`, `\` or `"`. Don't publish these with the retain flag, or the clock will repeat the upload or delete every time it reconnects.

The clock reports the result on `clock/<id>/files/status`:

```json
{"action":"upload","set":"faces","name":"neon","status":"ok"}
```

Instead of `ok`, `status` can be `invalid name`, `unknown set`, `unknown action`, `not a .tar.gz file`, `not enough space`, `could not create file`, `write failed`, `rename failed` or `file not found`.

For example, with Mosquitto's command-line client:

```bash
mosquitto_pub -h <broker> -u <user> -P <password> \
  -t clock/A1B2C3ipstube/files/upload/faces/neon -f neon.tar.gz
```

## Offering an update over MQTT

The clock's **Firmware** update entity offers whatever release is described on `clock/<id>/ota/latest`. Tube Display publishes that for you.

GitHub serves release files over HTTPS only, which the clock can't download, so put the firmware on a plain `http://` server on your network (for example Home Assistant's `/local` folder, `http://<home-assistant>:8123/local/firmware-ipstube-X.bin`) and publish, retained:

```json
{"version":"X","url":"http://<home-assistant>:8123/local/firmware-ipstube-X.bin","md5":"<32 hex>","release_url":"https://github.com/nict41/HA-Tubes/releases/tag/vX","title":"HA Tubes X"}
```

Only `http://` URLs work, the clock doesn't have enough memory for TLS. The entity's state is on `clock/<id>/ota/state` (retained), and the install command goes to `clock/<id>/set/ota_install` with payload `install` (don't set the retain flag).
