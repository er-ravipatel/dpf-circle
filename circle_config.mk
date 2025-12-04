# Configuration for Circle - Digital Photo Frame

# Target: Raspberry Pi Zero 2 W (uses Pi 3 architecture in Circle)
RASPPI = 3

# Architecture: AArch64
AARCH = 64

# Enable Add-ons
# - wifi: For internal Wi-Fi
# - net: For networking stack
# - fatfs: For SD card and USB storage
# - usb: For USB Host (Mass Storage)
# - sched: For multi-tasking (needed by networking/wifi)
CIRCLE_ADDONS = wifi net fatfs usb sched
