# Led4TspS — RGB LED Controller for TrimUI Smart Pro S (TG5050)

A native app to control the RGB LEDs of the joysticks and center logo independently, with color persistence across reboots.

**by Axelinho-Oh**

## Features

- Independent color control for Left Joystick, Right Joystick, and Center Logo
- 13 colors + Off
- Color persists after reboot automatically
- English / Spanish language toggle
- Self-installing: creates all required system files on first launch
- Built with SDL2, runs natively on Stock OS

## Installation

1. Copy `Led4TspS.pak/` to `SDCARD/Apps/`
2. Add the compiled `led4tsps` binary inside the pak (see **Building from source**)
3. Open from the Apps menu — everything else is set up automatically on first run

## Controls

| Button | Action |
|--------|--------|
| D-pad / Left stick | Navigate |
| A | Select / Apply |
| B | Cancel / Save & Exit |

## How it works

- On first launch, automatically creates:
  - `/mnt/SDCARD/System/etc/led_config.sh` — color loop that runs in background
  - `/mnt/SDCARD/System/starts/led_start.sh` — restores color on every reboot
- Uses `/sys/class/led_anim/` sysfs interface (TG5050 stock kernel driver)
- Saves state to `/mnt/SDCARD/System/etc/led_state.txt`
- Center logo uses GRB color format — handled automatically

## Building from source

Requires Docker.

```sh
git clone https://github.com/Maxwell-SS/trimui-smart-pro-build-system
cd trimui-smart-pro-build-system
docker build -t trimui-build .

cp -r path/to/ledcontrol-src workspace/

docker run --rm -v "$(pwd)/workspace:/app" trimui-build sh -c \
  "cd /app/ledcontrol-src && /sdk/aarch64-linux-gnu-7.5.0-linaro/bin/aarch64-linux-gnu-gcc \
  -Wall -O2 \
  --sysroot=/sdk/aarch64-linux-gnu-7.5.0-linaro/aarch64-linux-gnu/libc \
  -I/sdk/aarch64-linux-gnu-7.5.0-linaro/aarch64-linux-gnu/libc/usr/include \
  -I/sdk/usr/include -I/sdk/usr/include/SDL2 \
  -o led4tsps main.c \
  -L/sdk/usr/lib -lSDL2 -lSDL2_ttf -lfreetype -lz -lbz2 -lm"

cp workspace/ledcontrol-src/led4tsps Led4TspS.pak/led4tsps
```

## LED sysfs reference (TG5050)

| File | Description |
|------|-------------|
| `effect_l` / `effect_r` / `effect_m` | Effect type (4=static) |
| `effect_rgb_hex_l` / `_r` | Color in hex, 23 values space-separated |
| `effect_rgb_hex_m` | Color for center logo (GRB format, 1 value) |
| `effect_cycles_*` | -1 = loop forever |
| `effect_enable` | 1 = enable |

## License

MIT
