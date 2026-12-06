# PrismTide

A pocket-sized cyber aquarium and nine other animated scenes for an ESP32-S3, a 240 × 240 display, and a reflective prism. PrismTide runs offline and draws each frame directly on the device.

<img src="docs/prismtide-demo-retouched.png" width="480" alt="Retouched photo of the PrismTide prototype in Aquarium mode">

AI-retouched from [the original video still](docs/prismtide-demo.jpg).

## Controls

| Control | Action |
| --- | --- |
| Tap **BOOT** | Play the next scene. The tenth scene wraps back to the aquarium. |
| Hold **BOOT** for about 0.7 seconds | Switch between single-face and four-face layouts. |
| Tap **Volume Down** | Rotate the single-face view 90° or flip all four views vertically. |

Single-face mode centers and enlarges the scene for a cube beam splitter. Four-face mode places a copy along each edge for a four-sided reflector with its small end centered on the display. Layout and orientation survive a reboot. The aquarium is the first scene after power-up.

At 115200 baud, the USB serial commands `N`, `M`, and `O` also select the next scene, change the layout, and change the orientation.

## Scenes

![Nine PrismTide scenes: Saturn Rings, Deep-Sea Jellyfish, Hyperspace Portal, Neon Fireworks, Rainy Night Railway, Moonrise Valley, Rocket Launch, Digital Butterfly, and Floating Lotus](docs/prismtide-scenes.png)

One still per scene, rendered from the firmware's animation code.

1. **Cyber Aquarium** — Neon fish, bubbles, and swaying aquatic plants.
2. **Saturn Rings** — A golden ring system and an orbiting moon.
3. **Deep-Sea Jellyfish** — Pulsing bodies and glowing tentacles.
4. **Hyperspace Portal** — Expanding rings around a floating crystal.
5. **Neon Fireworks** — Three staggered launches and bursts.
6. **Rainy Night Railway** — A train passes a skyline through falling rain.
7. **Moonrise Valley** — A crescent moon, mountain ridges, and rippling water.
8. **Rocket Launch** — A rocket accelerates into the stars.
9. **Digital Butterfly** — Luminous wings and drifting sparks.
10. **Floating Lotus** — A flower opens above spreading ripples.

## Hardware

The prototype uses a Xiaozhi ESP32-S3 board with 16 MB flash, 8 MB octal PSRAM, a 240 × 240 ST7789 SPI LCD, and a cube beam splitter. The firmware uses the ESP32-S3 native USB serial connection. The original prototype was checked at approximately 30 FPS in single-face mode on all ten scenes.

| Signal | GPIO |
| --- | ---: |
| LCD MOSI | 10 |
| LCD SCLK | 9 |
| LCD CS | 14 |
| LCD DC | 8 |
| LCD RESET | 18 |
| LCD backlight enable | 13 |
| Board power boost enable | 21 |
| BOOT button | 0 |
| Volume Down button | 39 |

The LCD uses BGR color order and inversion. The driver initializes SPI at 40 MHz in mode 3 and switches to 80 MHz for frame transfers on the prototype. For a different board or longer display wiring, check the GPIO assignments, PSRAM type, color order, and transfer clock before flashing.

## Build and flash

Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html), then run these commands from the repository root:

```sh
pio run -e s3
pio run -e s3 -t upload
```

PlatformIO installs the pinned ESP32 platform and TFT_eSPI dependency. The upload target programs the bootloader, partition table, and application, so back up any existing firmware before using it on a board you already use.

For a board that already has a confirmed compatible bootloader, OTA state, and application partition at `0x10000`, the prototype was updated by writing only the built application image:

```sh
esptool --chip esp32s3 --port YOUR_SERIAL_PORT write-flash 0x10000 .pio/build/s3/firmware.bin
```

## License

[MIT](LICENSE).
