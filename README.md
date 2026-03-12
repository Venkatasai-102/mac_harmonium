# Mac Harmonium

A virtual harmonium that uses your MacBook's lid angle sensor as bellows. Open and close the lid to control volume — just like pumping a real harmonium.

![macOS](https://img.shields.io/badge/platform-macOS-blue)
![Python 3](https://img.shields.io/badge/python-3.x-green)
![No Dependencies](https://img.shields.io/badge/dependencies-none-brightgreen)

## How It Works

1. **`lidangle.c`** reads the MacBook lid angle via macOS IOKit HID APIs
2. **`server.py`** exposes the angle through a local HTTP server at `/api/angle`
3. **`index.html`** renders a playable harmonium keyboard in the browser, using the Web Audio API for sound synthesis and the lid angle to drive bellows volume and animation

No external libraries or frameworks — just C, Python stdlib, and vanilla JavaScript.

## Requirements

- **macOS** (uses IOKit for the lid angle sensor)
- **Python 3**
- **Clang** (ships with Xcode Command Line Tools)

## Quick Start

```bash
python3 server.py
```

Then open [http://localhost:8420](http://localhost:8420) in your browser.

The server automatically compiles `lidangle.c` on first run if the binary doesn't exist.

## Keyboard Layout

Play notes using your computer keyboard:

| Key | Note |
|-----|------|
| A S D F G H J | Sa Re Ga Ma Pa Dha Ni |
| K L ; | Sa' Re' Ga' (upper octave) |
| W E T Y U O P | Sharps / Komal notes |

## Manual Build

If you want to compile the lid angle sensor binary yourself:

```bash
clang -o lidangle lidangle.c -framework IOKit -framework CoreFoundation
```

## API

| Endpoint | Response |
|----------|----------|
| `GET /api/angle` | `{"angle": 90, "status": "ok"}` |

## Project Structure

```
mac_harmonium/
├── lidangle.c   # C program — reads MacBook lid angle via IOKit
├── server.py    # Python HTTP server — serves the app and lid angle API
└── index.html   # Single-page app — harmonium UI, audio, and bellows animation
```

## Troubleshooting

- **Sensor not found**: Make sure you're on a MacBook with a lid angle sensor. External displays and desktops won't work.
- **Permission issues**: The HID device may require running with elevated privileges on some macOS versions.
- **No sound**: Click anywhere on the page first — browsers require a user gesture before allowing audio playback.

## License

MIT
