#ifndef _USB_MANAGER_H_
#define _USB_MANAGER_H_

#include <circle/usb/usbhost.h>

class CUSBManager {
public:
    CUSBManager(CUSBHost *pHost);
    
    bool Initialize();
    bool Update(); // Check for insertion/removal

    bool IsMounted() const;

private:
    CUSBHost *m_pHost;
    bool m_bMounted;
};

#endif
