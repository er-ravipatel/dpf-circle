#ifndef _CONFIG_MANAGER_H_
#define _CONFIG_MANAGER_H_

#include <circle/types.h>
#include <circle/string.h>
#include <string.h> // Required for strncpy

class CConfigManager {
public:
    CConfigManager();

    bool Load(const char *pPath);
    bool Save(const char *pPath);

    const char *GetSSID() const { return m_SSID; }
    const char *GetPassword() const { return m_Password; }
    const char *GetPlaylistUrl() const { return m_PlaylistUrl; }
    void SetPlaylistUrl(const char *pUrl) { strncpy(m_PlaylistUrl, pUrl, 127); m_PlaylistUrl[127] = '\0'; }

    const char *GetHostname() const { return m_Hostname; }
    void SetHostname(const char *pName) { strncpy(m_Hostname, pName, 63); m_Hostname[63] = '\0'; }

    unsigned GetInterval() const { return m_nInterval; }
    void SetInterval(unsigned nSeconds) { m_nInterval = nSeconds; }

    unsigned GetWidth() const { return m_nWidth; }
    void SetWidth(unsigned w) { m_nWidth = w; }

    unsigned GetHeight() const { return m_nHeight; }
    void SetHeight(unsigned h) { m_nHeight = h; }
    
    // Validation
    bool ValidateResolution(unsigned width, unsigned height) const;
    
    // Last working resolution (fallback)
    unsigned GetLastWorkingWidth() const { return m_nLastWorkingWidth; }
    unsigned GetLastWorkingHeight() const { return m_nLastWorkingHeight; }
    void SetLastWorkingResolution(unsigned width, unsigned height);
    
    void SetSSID(const char *s);
    void SetPassword(const char *s);

private:
    char m_SSID[64];
    char m_Password[64];
    char m_PlaylistUrl[128];
    char m_Hostname[64];
    unsigned m_nInterval;
    unsigned m_nWidth;
    unsigned m_nHeight;
    unsigned m_nLastWorkingWidth;
    unsigned m_nLastWorkingHeight;
};

#endif
