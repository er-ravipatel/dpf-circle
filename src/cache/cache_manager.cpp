#include "cache_manager.h"
#include "../platform/logger.h"
#include "../fs/fs_manager.h"
#include <circle/util.h>

CCacheManager::CCacheManager()
{
}

bool CCacheManager::Initialize()
{
    // Ensure /cache directory exists
    // Circle FATFS doesn't have mkdir easily accessible via CFile?
    // We assume it exists or we create it.
    // For now, we assume user created it or we fail gracefully.
    return true;
}

// Simple hash function to generate filename from URL
static unsigned Hash(const char *str)
{
    unsigned hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c;
    return hash;
}

bool CCacheManager::GetCachedPath(const char *pUrl, char *pOutPath)
{
    unsigned h = Hash(pUrl);
    // Preserve extension if possible, or assume .bmp/.rgba based on URL?
    // Let's just append .img for simplicity or try to guess.
    // If URL ends in .bmp, use .bmp.
    const char *ext = ".img";
    if (strstr(pUrl, ".bmp")) ext = ".bmp";
    else if (strstr(pUrl, ".rgba")) ext = ".rgba";
    else if (strstr(pUrl, ".jpg")) ext = ".jpg";
    else if (strstr(pUrl, ".png")) ext = ".png";

    sprintf(pOutPath, "/cache/%08x%s", h, ext);
    
    CFSManager fs;
    return fs.FileExists(pOutPath);
}

void CCacheManager::GetSavePath(const char *pUrl, char *pOutPath)
{
    // Same logic as GetCachedPath but doesn't check existence
    unsigned h = Hash(pUrl);
    const char *ext = ".img";
    if (strstr(pUrl, ".bmp")) ext = ".bmp";
    else if (strstr(pUrl, ".rgba")) ext = ".rgba";
    else if (strstr(pUrl, ".jpg")) ext = ".jpg"; // We don't support JPG yet but...
    else if (strstr(pUrl, ".png")) ext = ".png";

    sprintf(pOutPath, "/cache/%08x%s", h, ext);
}

void CCacheManager::Cleanup()
{
    // TODO: Implement LRU or size limit
    // For now, infinite cache
}
