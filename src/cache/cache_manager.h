#ifndef _CACHE_MANAGER_H_
#define _CACHE_MANAGER_H_

#include <circle/types.h>

class CCacheManager {
public:
    CCacheManager();

    bool Initialize();

    // Get local path for a given URL (hash or filename)
    // Returns true if file exists in cache
    bool GetCachedPath(const char *pUrl, char *pOutPath);

    // Get path where to save a new file
    void GetSavePath(const char *pUrl, char *pOutPath);

    // Clean up cache if needed
    void Cleanup();
};

#endif
