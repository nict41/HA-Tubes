# Contributing

Bug reports, ideas and pull requests are welcome. For a larger change, please
[open an issue](https://github.com/nict41/HA-Tubes/issues) first so we can agree
on the approach.

Changes to the **Tube Display** app belong in the
[app repository](https://github.com/nict41/nict41-s-HA-Apps).

## Repository layout

| Path | What it is |
|---|---|
| `src/`, `include/`, `lib/` | The firmware |
| `web/` | The clock's web UI, packed into the file system image |
| `platformio.ini` | One build environment for each supported clock |
| `installer/` | The web installer page |
| `tools/` | Release checks, tests and helper scripts |
| `docs/` | The guides |

## Building

The firmware is a [PlatformIO](https://platformio.org/) project:

```bash
pio run -e ipstube_ha              # firmware
pio run -e ipstube_ha -t buildfs   # file system image, needs Node.js
```

## Checks

Every pull request builds all the clocks, and any compiler warning fails the
build. These checks run too, and are quick to run yourself:

```bash
pip install pillow requests
python3 tools/check_release.py
python3 tools/native_tests.py      # needs g++
python3 -m unittest tools/test_send_panel.py -v
```

To try a pull request on a clock before it is merged, download the
**release-files** artifact from its CI run.

## Pull requests

1. Create a branch from `main`.
2. Keep each pull request to one change.
3. Update the [User Guide](docs/user-guide.md) if a setting or page changes, and the
   [HTTP and MQTT reference](docs/api.md) if a request or topic does.
4. Say which clock you tested on, or that you could not test on one.

[Making a release](docs/releasing.md) is described separately.

## Licence

By contributing you agree that your work is released under the
[MIT License](LICENSE).
