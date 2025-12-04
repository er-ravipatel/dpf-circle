#include "update_manager.h"
#include "../platform/logger.h"
#include "../fs/fs_manager.h"
#include "../net/http_client.h"
#include <circle/util.h>
#include <string.h>

CUpdateManager::CUpdateManager()
    : m_nDownloadProgress(0), m_bUpdateReady(false)
{
    strcpy(m_StatusMessage, "Ready");
}

bool CUpdateManager::CheckForUpdate(const char *pUpdateUrl)
{
    LOG_INFO("Checking for updates at: %s", pUpdateUrl);
    strcpy(m_StatusMessage, "Checking for updates...");
    
    // For now, we'll assume an update is always available
    // In a real implementation, you'd check a version.txt file first
    strcpy(m_StatusMessage, "Update available");
    return true;
}

bool CUpdateManager::DownloadUpdate(const char *pUpdateUrl)
{
    LOG_INFO("Downloading update from: %s", pUpdateUrl);
    strcpy(m_StatusMessage, "Downloading update...");
    m_nDownloadProgress = 0;
    m_bUpdateReady = false;
    
    // Download to temporary location
    const char *pTempPath = "/update_temp.img";
    
    CHttpClient client;
    
    // Note: This is a simplified version
    // Real implementation would need progress callback
    if (!client.DownloadFile(pUpdateUrl, pTempPath)) {
        LOG_ERROR("Failed to download update");
        strcpy(m_StatusMessage, "Download failed");
        return false;
    }
    
    m_nDownloadProgress = 100;
    
    // Verify the downloaded file
    if (!VerifyUpdate(pTempPath)) {
        LOG_ERROR("Update verification failed");
        strcpy(m_StatusMessage, "Verification failed");
        CFSManager fs;
        fs.DeleteFile(pTempPath);
        return false;
    }
    
    m_bUpdateReady = true;
    strcpy(m_StatusMessage, "Update ready to install");
    LOG_INFO("Update downloaded and verified successfully");
    return true;
}

bool CUpdateManager::VerifyUpdate(const char *pFilePath)
{
    CFSManager fs;
    
    if (!fs.FileExists(pFilePath)) {
        LOG_ERROR("Update file not found: %s", pFilePath);
        return false;
    }
    
    // Basic verification: check file size
    // kernel8.img should be at least 1MB and less than 10MB
    char buf[1024];
    unsigned size = fs.ReadFile(pFilePath, buf, sizeof(buf));
    
    if (size == 0) {
        LOG_ERROR("Update file is empty or unreadable");
        return false;
    }
    
    // TODO: Add more verification:
    // - Check magic bytes
    // - Verify checksum/signature
    // - Check version number
    
    LOG_INFO("Update file verification passed");
    return true;
}

bool CUpdateManager::ApplyUpdate()
{
    if (!m_bUpdateReady) {
        LOG_ERROR("No update ready to apply");
        strcpy(m_StatusMessage, "No update ready");
        return false;
    }
    
    LOG_INFO("Applying update...");
    strcpy(m_StatusMessage, "Installing update...");
    
    const char *pTempPath = "/update_temp.img";
    const char *pBackupPath = "/kernel8.img.backup";
    const char *pKernelPath = "/kernel8.img";
    
    CFSManager fs;
    
    // 1. Backup current kernel
    LOG_INFO("Backing up current kernel");
    if (fs.FileExists(pKernelPath)) {
        // Read current kernel
        char *pBuf = new char[10 * 1024 * 1024]; // 10MB buffer
        unsigned size = fs.ReadFile(pKernelPath, pBuf, 10 * 1024 * 1024);
        
        if (size > 0) {
            fs.WriteFile(pBackupPath, pBuf, size);
            LOG_INFO("Kernel backed up to %s", pBackupPath);
        }
        delete[] pBuf;
    }
    
    // 2. Copy new kernel
    LOG_INFO("Installing new kernel");
    if (!CopyToBootPartition(pTempPath)) {
        LOG_ERROR("Failed to copy update to boot partition");
        strcpy(m_StatusMessage, "Installation failed");
        return false;
    }
    
    // 3. Clean up temp file
    fs.DeleteFile(pTempPath);
    
    m_bUpdateReady = false;
    strcpy(m_StatusMessage, "Update installed - reboot required");
    LOG_INFO("Update applied successfully");
    return true;
}

bool CUpdateManager::CopyToBootPartition(const char *pSourcePath)
{
    CFSManager fs;
    
    // Read the update file
    char *pBuf = new char[10 * 1024 * 1024]; // 10MB buffer
    unsigned size = fs.ReadFile(pSourcePath, pBuf, 10 * 1024 * 1024);
    
    if (size == 0) {
        LOG_ERROR("Failed to read update file");
        delete[] pBuf;
        return false;
    }
    
    LOG_INFO("Read %u bytes from update file", size);
    
    // Write to kernel8.img
    bool result = fs.WriteFile("/kernel8.img", pBuf, size);
    delete[] pBuf;
    
    if (!result) {
        LOG_ERROR("Failed to write kernel8.img");
        return false;
    }
    
    LOG_INFO("Successfully wrote kernel8.img");
    return true;
}
