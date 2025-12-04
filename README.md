# Digital Photo Frame (Circle Bare-Metal)

A bare-metal C++ digital photo frame for Raspberry Pi Zero 2 W, using the [Circle](https://github.com/rsta2/circle) framework.

## Features
- **Offline Mode**: Slideshow from SD card (`/photos`) and USB Mass Storage.
- **Online Mode**: Downloads images from a JSON playlist URL over Wi-Fi.
- **Setup Mode**: SoftAP + Captive Portal for configuring Wi-Fi and Playlist URL.
- **Graphics**: 800x480 32-bit, double-buffered, fade transitions, Ken Burns effect.
- **Cache**: Caches downloaded images to SD card.

## Prerequisites
- Raspberry Pi Zero 2 W (or Pi 3B+).
- ARM AArch64 Toolchain (e.g., `aarch64-none-elf-`).
- [Circle](https://github.com/rsta2/circle) framework source code.

## Build Instructions

1. **Clone Circle**:
   ```bash
   git clone https://github.com/rsta2/circle.git
   cd circle
   # Optionally checkout a stable tag if needed, but master is usually fine.
   ```

2. **Configure Circle**:
   Edit `circle/Rules.mk` or ensure your environment variables are set for the toolchain path.
   Example `Rules.mk` snippet:
   ```makefile
   PREFIX = aarch64-none-elf-
   ```

3. **Build Circle**:
   ```bash
   cd circle
   ./makeall
   ```

4. **Build DPF Project**:
   Assuming `dpf-circle` is a sibling of `circle`:
   ```bash
   cd ../dpf-circle
   make
   ```
   This will produce `kernel8.img`.

## Installation

1. Format a micro SD card as FAT32.
2. Copy the following files to the root of the SD card:
   - `kernel8.img` (from build step)
   - `boot/config.txt`
   - Firmware files from `circle/boot/` (`bootcode.bin`, `start.elf`, `fixup.dat`)
   - Wi-Fi firmware from `circle/addon/wlan/firmware/` (`brcmfmac43430-sdio.bin`, `brcmfmac43430-sdio.txt` renamed if necessary to match what Circle expects, usually `brcmfmac43430-sdio.bin` and `brcmfmac43430-sdio.txt` are standard for Zero 2 W / Pi 3).
3. Create a `/photos` directory and add some `.bmp` or `.rgba` images.
4. (Optional) Create `/dpf.cfg` manually, or let the device boot into Setup Mode.

## Usage

### First Boot & Setup
1. Power on.
2. If no config is found, the device creates a Wi-Fi Access Point named `DPF-SETUP`.
3. Connect to this AP with your phone/laptop.
4. Open `http://192.168.4.1`.
5. Enter your Wi-Fi credentials and Playlist URL.
6. Click "Save & Restart".

**Note**: 
- **First Boot**: The device will stay in Setup Mode indefinitely, showing a QR code and instructions.
- **Subsequent Boots**: If Wi-Fi fails, it will wait 2 minutes in Setup Mode before falling back to Offline Mode.
- **USB Override**: If you insert a USB drive with photos at any time during Setup Mode, the device will immediately switch to Offline Mode and start the slideshow.

### Offline Mode
- If Wi-Fi fails or is not configured, the device enters Offline Mode.
- It plays images from:
  - `/photos/` directory on the SD card.
  - (Optional) `/photos/` directory on a connected USB drive.
- To use: Simply copy `.bmp` or `.rgba` files to the `/photos` folder.

### Assets
The `assets/` folder on the SD card should contain:
- `logo.bmp`: Company logo (approx 200x100).
- `qr_code.bmp`: QR Code for Wi-Fi `DPF-SETUP` (approx 200x200).
- `splash.bmp`: Boot splash screen.

### Supported Formats
With `stb_image.h` installed, the frame supports:
- **JPG / JPEG**
- **PNG** (Including iPhone/iPad "CgBI" PNGs)
- **BMP**
- **GIF** (Non-animated, first frame only)
- **TGA**
- **PSD** (Composite view)
- **Raw RGBA** (Fastest)

**Note**: **HEIC** (High Efficiency Image Format, default on newer iPhones) is **NOT** supported due to patent/complexity reasons. Please convert HEIC photos to JPG or PNG.

### Enabling Multi-Format Support
To support these formats (except BMP/RGBA which are native):

1.  **Download `stb_image.h`**:
    Download the header file from [stb_image.h](https://raw.githubusercontent.com/nothings/stb/master/stb_image.h).
2.  **Place it**:
    Copy `stb_image.h` into the `dpf-circle/src/fs/` directory.
3.  **Rebuild**:
    Run `make clean` and `make`.

Once enabled, you can copy files of any supported type to `/photos`!

### Preparing Photos (Legacy / Fast Mode)
If you prefer not to use `stb_image` (it is slower than raw loading), you can still use the converter:

1.  **Install Python Dependencies**:
    ```bash
    pip install pillow
    ```
2.  **Run the Converter**:
    ```bash
    cd tools
    python png2rgba.py /path/to/your/photo.jpg
    ```
3.  **Copy Files**:
    Take the generated `.rgba` file and copy it to the `/photos` folder on your SD card or USB drive.

**Tip**: You can convert multiple files at once:
```bash
python png2rgba.py *.jpg
```
