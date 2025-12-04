#ifndef _WIFI_MANAGER_H_
#define _WIFI_MANAGER_H_

#include <circle/net/net.h>
#include <circle/addon/wifi/wlan.h>

class CWifiManager {
public:
    CWifiManager(CNetSubSystem *pNet);
    ~CWifiManager();

    bool Initialize();

    // Connect to AP (STA mode)
    bool Connect(const char *pSSID, const char *pPassword);

    // Start SoftAP (AP mode)
    bool StartAP(const char *pSSID, const char *pPassword);

    bool IsConnected();

private:
    CNetSubSystem *m_pNet;
    CWLAN *m_pWLAN;
};

#endif
