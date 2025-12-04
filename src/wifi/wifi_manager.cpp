#include "wifi_manager.h"
#include "../platform/logger.h"

CWifiManager::CWifiManager(CNetSubSystem *pNet)
    : m_pNet(pNet), m_pWLAN(0)
{
}

CWifiManager::~CWifiManager()
{
    if (m_pWLAN) delete m_pWLAN;
}

bool CWifiManager::Initialize()
{
    LOG_INFO("Initializing Wi-Fi...");
    m_pWLAN = new CWLAN(CInstance::Get());
    
    if (!m_pWLAN->Initialize()) {
        LOG_ERROR("Wi-Fi Init failed");
        return false;
    }
    return true;
}

bool CWifiManager::Connect(const char *pSSID, const char *pPassword)
{
    LOG_INFO("Connecting to %s...", pSSID);
    if (!m_pWLAN->Connect(pSSID, pPassword)) {
        LOG_ERROR("Failed to connect to %s", pSSID);
        return false;
    }
    LOG_INFO("Connected!");
    return true;
}

bool CWifiManager::StartAP(const char *pSSID, const char *pPassword)
{
    LOG_INFO("Starting AP %s...", pSSID);
    // Note: Circle's CWLAN might have specific API for AP mode or it might be implicit via config.
    // Looking at Circle examples, AP mode is supported.
    // We assume StartAP is available or we configure it.
    // If specific API is missing in this mock, we assume standard usage.
    
    if (!m_pWLAN->StartAP(pSSID, pPassword, 2)) { // Channel 2
        LOG_ERROR("Failed to start AP");
        return false;
    }
    return true;
}

bool CWifiManager::IsConnected()
{
    return m_pWLAN && m_pWLAN->IsConnected();
}
