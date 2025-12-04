#include "usb_manager.h"
#include "../platform/logger.h"

CUSBManager::CUSBManager(CUSBHost *pHost)
    : m_pHost(pHost), m_bMounted(false)
{
}

bool CUSBManager::Initialize()
{
    // USB Host is initialized by Kernel.
    // We just monitor.
    return true;
}

bool CUSBManager::Update()
{
    // Check for Mass Storage Class (0x08)
    // We iterate through possible addresses (1..127)
    // This is a bit brute-force but works if we don't have a device list.
    // CUSBHost::GetDevice(addr) returns CUSBDevice*
    
    m_bMounted = false;
    for (unsigned i = 1; i <= 127; ++i) {
        CUSBDevice *pDev = m_pHost->GetDevice(i);
        if (pDev && pDev->GetClass() == 0x08) { // Mass Storage
            m_bMounted = true;
            break;
        }
    }
    return m_bMounted;
}

bool CUSBManager::IsMounted() const
{
    return m_bMounted;
}
