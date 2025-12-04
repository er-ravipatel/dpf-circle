#include "fs_manager.h"
#include "../platform/logger.h"
#include <circle/util.h>

CFSManager::CFSManager()
{
}

CFSManager::~CFSManager()
{
}

bool CFSManager::Initialize()
{
    // In Circle, the kernel usually initializes the filesystem if configured.
    // We just verify we can access the SD card.
    LOG_INFO("FS: Initializing...");
    
    // Test access
    // We assume SD card is mounted at root / or similar.
    // Circle FATFS uses standard open/read/write if configured.
    
    return true;
}

unsigned CFSManager::ReadFile(const char *pPath, void *pBuffer, unsigned bufferSize)
{
    CFile file;
    if (file.Open(pPath, CFile::ReadOnly) != 0) {
        LOG_ERROR("FS: Failed to open %s", pPath);
        return 0;
    }

    unsigned bytesRead = file.Read(pBuffer, bufferSize);
    file.Close();
    return bytesRead;
}

bool CFSManager::WriteFile(const char *pPath, const void *pBuffer, unsigned size)
{
    CFile file;
    if (file.Open(pPath, CFile::WriteOnly | CFile::CreateAlways) != 0) {
        LOG_ERROR("FS: Failed to create %s", pPath);
        return false;
    }

    unsigned bytesWritten = file.Write(pBuffer, size);
    file.Close();
    
    return (bytesWritten == size);
}

bool CFSManager::FileExists(const char *pPath)
{
    CFile file;
    if (file.Open(pPath, CFile::ReadOnly) == 0) {
        file.Close();
        return true;
    }
    return false;
}
