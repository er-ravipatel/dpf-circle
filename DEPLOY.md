# How to Run on Real Hardware (Raspberry Pi Zero 2 W)

Since you are on Windows, the easiest way to build this project is using **WSL (Windows Subsystem for Linux)**. Don't worry, it's free and easy to set up!

## Step 1: Set up your Build Computer (Windows)

1.  **Install WSL**:
    *   Open **PowerShell** as Administrator.
    *   Type: `wsl --install` and press Enter.
    *   Restart your computer when asked.
    *   After restart, open "Ubuntu" from your Start menu and create a username/password.

2.  **Install the Compiler**:
    *   In the Ubuntu terminal, type these commands (press Enter after each):
        ```bash
        sudo apt update
        sudo apt install make gcc-aarch64-linux-gnu g++-aarch64-linux-gnu git
        ```

## Step 2: Get the Code & Libraries

1.  **Navigate to your project**:
    *   In Ubuntu, your Windows drives are under `/mnt/`.
    *   Go to your project folder:
        ```bash
        cd /mnt/e/Work/Circle-Baremetal-raspberry-PI/
        ```

2.  **Download Circle (The Framework)**:
    *   You need the Circle library next to your `dpf-circle` folder.
    *   Run:
        ```bash
        git clone https://github.com/rsta2/circle.git
        ```

3.  **Download `stb_image.h`**:
    *   Download [stb_image.h](https://raw.githubusercontent.com/nothings/stb/master/stb_image.h).
    *   Save it into: `dpf-circle/src/fs/`.

## Step 3: Build the Kernel

1.  **Go to the project folder**:
    ```bash
    cd dpf-circle
    ```

2.  **Compile**:
    ```bash
    make
    ```
    *   If everything goes well, you will see a file called `kernel8.img` created in the folder. This is your program!

## Step 4: Prepare the SD Card

1.  **Format the SD Card**:
    *   Insert your SD card into your Windows PC.
    *   Format it as **FAT32**.

2.  **Download Boot Files**:
    *   The Raspberry Pi needs some basic files to start up. Download them from the [Official Firmware Repo](https://github.com/raspberrypi/firmware/tree/master/boot).
    *   You need these 3 files:
        *   `bootcode.bin`
        *   `start.elf`
        *   `fixup.dat`
    *   *Tip: You can just download the latest "Raspberry Pi OS Lite", write it to the SD card with "Raspberry Pi Imager", and then DELETE everything except those files. That's often easier!*

3.  **Copy Files to SD Card**:
    Copy the following files to the **root** (main folder) of your SD card:
    *   `bootcode.bin` (from Step 4.2)
    *   `start.elf` (from Step 4.2)
    *   `fixup.dat` (from Step 4.2)
    *   `config.txt` (from `dpf-circle/boot/config.txt`)
    *   `kernel8.img` (The file you built in Step 3)

4.  **Create Folders**:
    *   Create a folder called `assets` on the SD card.
        *   Copy `logo.bmp` and `qr_code.bmp` inside it.
        *   **Create a folder called `web` inside `assets`**.
        *   Copy everything from `dpf-circle/src/web/` (`index.html`, `style.css`, `script.js`) into `assets/web/`.
    *   Create a folder called `photos` on the SD card.
        *   Copy your `.jpg`, `.png`, or `.bmp` photos inside it.

## Step 5: Run it!

1.  Eject the SD card safely.
2.  Put it into your Raspberry Pi Zero 2 W.
3.  Connect the HDMI screen.
4.  Plug in the power.
5.  **Wait**:
    *   You should see the "Rainbow Screen" for a split second.
    *   Then you should see your **Setup Screen** (QR Code) or your **Slideshow**!

## Troubleshooting
- **Rainbow Screen stays forever?**
  - Check `config.txt`. Make sure it says `arm_64bit=1`.
  - Make sure you have `kernel8.img` (not `kernel7.img`).
- **Black Screen?**
  - Check your HDMI cable.
  - Check if `start.elf` is on the card.
- **Forgot Wi-Fi Password? (Factory Reset)**
  - Create an empty file called `factory_reset.txt` on the SD card.
  - Insert it into the Pi and turn it on.
  - The device will reset its settings and show the Setup Screen again.

## Web Interface
The device now hosts a full web interface for management.
- **Dashboard**: http://192.168.4.1 (in Setup Mode) or device IP.
- **Upload**: You can upload photos directly from the browser.
- **Manage**: Delete photos you don't want.
