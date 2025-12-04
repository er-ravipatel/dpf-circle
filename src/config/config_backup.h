#ifndef _CONFIG_BACKUP_H_
#define _CONFIG_BACKUP_H_

#include <circle/types.h>

class CConfigBackup {
public:
    CConfigBackup();
    
    // Create backup of config file
    bool CreateBackup(const char *pConfigPath);
    
    // Restore from backup
    bool RestoreBackup(const char *pConfigPath);
    
    // Check if backup exists
    bool BackupExists(const char *pConfigPath);
    
    // Delete backup
    bool DeleteBackup(const char *pConfigPath);
    
private:
    void GetBackupPath(const char *pConfigPath, char *pBackupPath, unsigned maxLen);
};

#endif
