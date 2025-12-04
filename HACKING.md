# Hacking Guide

## Architecture
The project is built on the Circle framework (C++ bare metal).

### Modules
- **Kernel (`src/main.cpp`)**: Central state machine.
- **GFX (`src/gfx/`)**: Handles drawing. Uses a software framebuffer with double buffering.
- **WiFi (`src/wifi/`)**: Wraps Circle's `CWLAN` class. Handles STA and AP modes.
- **Net (`src/net/`)**: Network stack integration.
- **Captive (`src/captive/`)**: Simple HTTP server for configuration.

## Wi-Fi Details
Circle's WLAN add-on uses the Cypress/Infineon firmware.
- **STA Mode**: Connects to an existing AP.
- **AP Mode**: Creates a soft AP. Note that the Pi's Wi-Fi chip has limitations on number of clients.

## Adding Features
- **Transitions**: Modify `src/gfx/transitions.cpp`.
- **Image Formats**: Add loaders in `src/fs/image_loader.cpp`. Currently supports BMP and Raw RGBA.

## Debugging
- Serial logging is enabled on UART (GPIO 14/15) at 115200 baud.
- Use a USB-TTL adapter to view logs.
