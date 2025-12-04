#include "config_manager.h"
#include "config_backup.h"
#include "../platform/logger.h"
#include "../fs/fs_manager.h"
#include <circle/util.h>
#include <string.h> // For strcpy, strncpy, strlen
#include <stdlib.h> // For atoi

CConfigManager::CConfigManager()
    : m_nInterval(10), m_nWidth(800), m_nHeight(480),
      m_nLastWorkingWidth(800), m_nLastWorkingHeight(480)
{
    m_SSID[0] = '\0';
    m_Password[0] = '\0';
    m_PlaylistUrl[0] = '\0';
    strcpy(m_Hostname, "dpf"); // Default hostname
}

bool CConfigManager::Load(const char *pPath)
{
    CFSManager fs;
    if (!fs.FileExists(pPath)) {
        LOG_WARN("Config file %s not found", pPath);
        return false;
    }

    char *pBuf = new char[4096];
    unsigned len = fs.ReadFile(pPath, pBuf, 4096);
    if (len == 0) {
        delete[] pBuf;
        return false;
    }
    pBuf[len] = '\0';

    // Simple line parser
    char *pLine = strtok(pBuf, "\n");
    while (pLine) {
        // Trim CR
        char *pCR = strchr(pLine, '\r');
        if (pCR) *pCR = '\0';

        // Using strncmp for parsing
        if (strncmp(pLine, "SSID=", 5) == 0) {
            strncpy(m_SSID, pLine + 5, sizeof(m_SSID) - 1);
            m_SSID[sizeof(m_SSID) - 1] = '\0';
        } else if (strncmp(pLine, "PASSWORD=", 9) == 0) {
            strncpy(m_Password, pLine + 9, sizeof(m_Password) - 1);
            m_Password[sizeof(m_Password) - 1] = '\0';
        } else if (strncmp(pLine, "PLAYLIST_URL=", 13) == 0) {
            strncpy(m_PlaylistUrl, pLine + 13, sizeof(m_PlaylistUrl) - 1);
            m_PlaylistUrl[sizeof(m_PlaylistUrl) - 1] = '\0';
        } else if (strncmp(pLine, "HOSTNAME=", 9) == 0) {
            strncpy(m_Hostname, pLine + 9, sizeof(m_Hostname) - 1);
            m_Hostname[sizeof(m_Hostname) - 1] = '\0';
        } else if (strncmp(pLine, "INTERVAL=", 9) == 0) {
            m_nInterval = atoi(pLine + 9);
        } else if (strncmp(pLine, "WIDTH=", 6) == 0) {
            m_nWidth = atoi(pLine + 6);
        } else if (strncmp(pLine, "HEIGHT=", 7) == 0) {
            m_nHeight = atoi(pLine + 7);
        }
        pLine = strtok(0, "\n");
    }

    delete[] pBuf;
    LOG_INFO("Config loaded: SSID=%s, Hostname=%s, Interval=%u, Res=%ux%u", m_SSID, m_Hostname, m_nInterval, m_nWidth, m_nHeight);
    return true;
}

bool CConfigManager::Save(const char *pPath)
{
    // Create backup before saving
    CConfigBackup backup;
    if (backup.BackupExists(pPath)) {
        LOG_INFO("Previous backup exists, will be overwritten");
    }
    backup.CreateBackup(pPath);
    
    char *pBuf = new char[4096];
    sprintf(pBuf, "SSID=%s\nPASSWORD=%s\nPLAYLIST_URL=%s\nHOSTNAME=%s\nINTERVAL=%u\nWIDTH=%u\nHEIGHT=%u\n", 
            m_SSID, m_Password, m_PlaylistUrl, m_Hostname, m_nInterval, m_nWidth, m_nHeight);
    
    CFSManager fs;
    bool bResult = fs.WriteFile(pPath, pBuf, strlen(pBuf));
    delete[] pBuf;
    
    if (!bResult) {
        LOG_ERROR("Failed to save config, attempting to restore backup");
        backup.RestoreBackup(pPath);
    }
    
    return bResult;
}

void CConfigManager::SetSSID(const char *s) { strncpy(m_SSID, s, sizeof(m_SSID) - 1); m_SSID[sizeof(m_SSID) - 1] = '\0'; }
void CConfigManager::SetPassword(const char *s) { strncpy(m_Password, s, sizeof(m_Password) - 1); m_Password[sizeof(m_Password) - 1] = '\0'; }
void CConfigManager::SetPlaylistUrl(const char *s) { strncpy(m_PlaylistUrl, s, sizeof(m_PlaylistUrl) - 1); m_PlaylistUrl[sizeof(m_PlaylistUrl) - 1] = '\0'; }
void CConfigManager::SetHostname(const char *s) { strncpy(m_Hostname, s, sizeof(m_Hostname) - 1); m_Hostname[sizeof(m_Hostname) - 1] = '\0'; }
void CConfigManager::SetInterval(unsigned n) { m_nInterval = n; }

bool CConfigManager::ValidateResolution(unsigned width, unsigned height) const
{
    // Minimum: 320x240, Maximum: 1920x1080 (Pi Zero 2 W limit)
    if (width < 320 || width > 1920) return false;
    if (height < 240 || height > 1080) return false;
    return true;
}

void CConfigManager::SetLastWorkingResolution(unsigned width, unsigned height)
{
    m_nLastWorkingWidth = width;
    m_nLastWorkingHeight = height;
    LOG_INFO("Last working resolution set to: %ux%u", width, height);
}
