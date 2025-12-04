#ifndef _UPDATE_MANAGER_H_
#define _UPDATE_MANAGER_H_

#include <circle/types.h>

#define CURRENT_VERSION "1.0.0"
#define UPDATE_URL_DEFAULT "https://github.com/youruser/dpf-circle/releases/latest/download/kernel8.img"

class CUpdateManager {
public:
    CUpdateManager();
    
    // Check if update is available (compares versions)
    bool CheckForUpdate(const char *pUpdateUrl);
    
    // Download update to temporary location
    bool DownloadUpdate(const char *pUpdateUrl);
    
    // Apply downloaded update (copy to boot partition)
    bool ApplyUpdate();
    
    // Get current version
    const char *GetCurrentVersion() const { return CURRENT_VERSION; }
    
    // Get download progress (0-100)
    unsigned GetDownloadProgress() const { return m_nDownloadProgress; }
    
    // Get status message
    const char *GetStatusMessage() const { return m_StatusMessage; }
    
    // Check if update is downloaded and ready
    bool IsUpdateReady() const { return m_bUpdateReady; }
    
private:
    bool VerifyUpdate(const char *pFilePath);
    bool CopyToBootPartition(const char *pSourcePath);
    
    char m_StatusMessage[256];
    unsigned m_nDownloadProgress;
    bool m_bUpdateReady;
};

#endif
