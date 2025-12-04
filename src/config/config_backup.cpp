#include "config_backup.h"
#include "../platform/logger.h"
#include "../fs/fs_manager.h"
#include <circle/util.h>
#include <string.h>

CConfigBackup::CConfigBackup()
{
}

void CConfigBackup::GetBackupPath(const char *pConfigPath, char *pBackupPath, unsigned maxLen)
{
    // Create backup path: /dpf.cfg -> /dpf.cfg.backup
    strncpy(pBackupPath, pConfigPath, maxLen - 8);
    pBackupPath[maxLen - 8] = '\0';
    strcat(pBackupPath, ".backup");
}

bool CConfigBackup::CreateBackup(const char *pConfigPath)
{
    CFSManager fs;
    
    if (!fs.FileExists(pConfigPath)) {
        LOG_WARN("Config file %s does not exist, cannot create backup", pConfigPath);
        return false;
    }
    
    char backupPath[128];
    GetBackupPath(pConfigPath, backupPath, sizeof(backupPath));
    
    // Read original config
    char *pBuf = new char[4096];
    unsigned len = fs.ReadFile(pConfigPath, pBuf, 4096);
    
    if (len == 0) {
        LOG_ERROR("Failed to read config file for backup");
        delete[] pBuf;
        return false;
    }
    
    // Write to backup
    bool result = fs.WriteFile(backupPath, pBuf, len);
    delete[] pBuf;
    
    if (result) {
        LOG_INFO("Config backup created: %s", backupPath);
    } else {
        LOG_ERROR("Failed to create config backup");
    }
    
    return result;
}

bool CConfigBackup::RestoreBackup(const char *pConfigPath)
{
    CFSManager fs;
    
    char backupPath[128];
    GetBackupPath(pConfigPath, backupPath, sizeof(backupPath));
    
    if (!fs.FileExists(backupPath)) {
        LOG_WARN("Backup file %s does not exist", backupPath);
        return false;
    }
    
    // Read backup
    char *pBuf = new char[4096];
    unsigned len = fs.ReadFile(backupPath, pBuf, 4096);
    
    if (len == 0) {
        LOG_ERROR("Failed to read backup file");
        delete[] pBuf;
        return false;
    }
    
    // Write to config
    bool result = fs.WriteFile(pConfigPath, pBuf, len);
    delete[] pBuf;
    
    if (result) {
        LOG_INFO("Config restored from backup: %s", backupPath);
    } else {
        LOG_ERROR("Failed to restore config from backup");
    }
    
    return result;
}

bool CConfigBackup::BackupExists(const char *pConfigPath)
{
    CFSManager fs;
    char backupPath[128];
    GetBackupPath(pConfigPath, backupPath, sizeof(backupPath));
    return fs.FileExists(backupPath);
}

bool CConfigBackup::DeleteBackup(const char *pConfigPath)
{
    CFSManager fs;
    char backupPath[128];
    GetBackupPath(pConfigPath, backupPath, sizeof(backupPath));
    
    if (fs.FileExists(backupPath)) {
        bool result = fs.DeleteFile(backupPath);
        if (result) {
            LOG_INFO("Backup deleted: %s", backupPath);
        }
        return result;
    }
    
    return true; // Already doesn't exist
}
