#ifndef _FS_MANAGER_H_
#define _FS_MANAGER_H_

#include <circle/fs/fatfs/file.h>
#include <circle/fs/fatfs/filesystem.h>

class CFSManager {
public:
    CFSManager();
    ~CFSManager();

    bool Initialize();

    // Helper to read a file into a buffer
    // Returns number of bytes read, or 0 on error
    unsigned ReadFile(const char *pPath, void *pBuffer, unsigned bufferSize);

    // Helper to write a file
    bool WriteFile(const char *pPath, const void *pBuffer, unsigned size);

    // Check if file exists
    bool FileExists(const char *pPath);

private:
    // We might need multiple filesystems (SD, USB)
    // Circle's FATFS usually mounts the default drive.
    // We need to handle mounting USB if present.
};

#endif
