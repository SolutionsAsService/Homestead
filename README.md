# Homestead

ESP32 and Arduino hobby sketches, and one data sheet of natural wood sealers. Most sketches drive a small 128 x 32 SSD1306 OLED at I2C address 0x3C.

**Browse them with what each one does, what it needs and what the review found: see the `site/` folder** (published at homestead.shadw.app once deployed).

## Layout

- `ESP/` and `Joystick-and-Matrix/`: the sketches, one folder per sketch, named after it (the Arduino IDE needs that).
- `NaturalWoodSealers.yaml`: six natural finishes compared.
- `secrets.example.h` and `scripts/setup_secrets.py`: Wi-Fi and API keys live in an ignored `secrets.h`, never in a sketch.
- `site/` and `_src/`: the front end and the generator that builds it from the sketches (`python3 _src/build.py`, then `python3 _src/check_figures.py`).

## Using a sketch

1. Clone, then run `python3 scripts/setup_secrets.py` and fill in the `secrets.h` files it creates.
2. Install the ESP32 board package and the libraries the sketch lists.
3. Open the sketch folder in the Arduino IDE and upload. Serial monitor: 115200 baud.

Not every sketch has been compiled or run on hardware. See `site/review.html` for what a read-through found.

MIT licence. See CONTRIBUTING.md.
