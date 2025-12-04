#include "slideshow.h"
#include "../platform/utils.h"
#include "../platform/logger.h"
#include "../fs/image_loader.h"
#include "../fs/image_loader.h"
#include "../fs/fs_manager.h"
#include <fatfs/ff.h> // Direct FatFs access

// We need a JSON parser. For simplicity, we'll do a very hacky parse or use a lightweight lib.
// Since we can't easily add libs, I'll do a simple string search for "url": "..."

CSlideshow::CSlideshow(CGfxEngine *pGfx, CConfigManager *pConfig, CCacheManager *pCache)
    : m_pGfx(pGfx), m_pConfig(pConfig), m_pCache(pCache), m_pKenBurns(0),
      m_nCurrentIndex(0), m_pCurrentBuffer(0), m_State(STATE_LOADING)
{
    m_pKenBurns = new CKenBurns(pGfx);
    unsigned w = m_pConfig->GetWidth();
    unsigned h = m_pConfig->GetHeight();
    if (w == 0) w = 800;
    if (h == 0) h = 480;
    
    // Calculate memory requirement
    unsigned long memRequired = (unsigned long)w * h * 4; // 4 bytes per pixel
    unsigned long memMB = memRequired / (1024 * 1024);
    
    LOG_INFO("Allocating slideshow buffer: %ux%u (%lu MB)", w, h, memMB);
    
    // Attempt allocation
    m_pCurrentBuffer = new(std::nothrow) u32[w * h];
    
    if (!m_pCurrentBuffer) {
        LOG_ERROR("Failed to allocate %lu MB for slideshow buffer", memMB);
        // Fallback will be handled in Start()
    }
}

void CSlideshow::Start()
{
    LoadPlaylist();
    m_nLastSwitchTime = GetTicks();
    LoadNextImage();
}

void CSlideshow::LoadPlaylist()
{
    LOG_INFO("Loading playlist...");
    m_Playlist.clear();

    // 1. Add local photos from /photos
    DIR dir;
    FILINFO fno;
    FRESULT res = f_opendir(&dir, "/photos");
    if (res == FR_OK) {
        while (1) {
            res = f_readdir(&dir, &fno);
            if (res != FR_OK || fno.fname[0] == 0) break; // Break on error or end of dir
            
            if (fno.fattrib & AM_DIR) continue; // Skip directories
            
            // Check extension
            if (strstr(fno.fname, ".bmp") || strstr(fno.fname, ".BMP") ||
                strstr(fno.fname, ".rgba") || strstr(fno.fname, ".RGBA") ||
                strstr(fno.fname, ".jpg") || strstr(fno.fname, ".JPG") ||
                strstr(fno.fname, ".jpeg") || strstr(fno.fname, ".JPEG") ||
                strstr(fno.fname, ".png") || strstr(fno.fname, ".PNG") ||
                strstr(fno.fname, ".gif") || strstr(fno.fname, ".GIF") ||
                strstr(fno.fname, ".tga") || strstr(fno.fname, ".TGA") ||
                strstr(fno.fname, ".psd") || strstr(fno.fname, ".PSD")) 
            {
                SlideEntry entry;
                entry.url = std::string("/photos/") + fno.fname;
                entry.isLocal = true;
                entry.title = fno.fname;
                m_Playlist.push_back(entry);
                LOG_INFO("Found photo: %s", entry.url.c_str());
            }
        }
        f_closedir(&dir);
    } else {
        LOG_WARN("Failed to open /photos directory (res=%d)", res);
    }

    // 2. Download/Load JSON
    const char *pUrl = m_pConfig->GetPlaylistUrl();
    if (pUrl && strlen(pUrl) > 0) {
        char cachePath[64];
        m_pCache->GetSavePath(pUrl, cachePath);
        
        // Try to download if online (we assume we are online if we are here? 
        // Actually Main Kernel decides. We just try to read file if it exists or download.)
        // For now, assume Main Kernel downloaded it to cachePath or we try to read it.
        
        // Let's assume the file is at cachePath.
        CFSManager fs;
        char *pJson = new char[16384];
        unsigned len = fs.ReadFile(cachePath, pJson, 16384);
        if (len > 0) {
            pJson[len] = '\0';
            // Parse JSON (Hacky)
            char *p = pJson;
            while ((p = strstr(p, "\"url\""))) {
                p = strchr(p, ':');
                if (!p) break;
                p = strchr(p, '"');
                if (!p) break;
                p++; // Start of URL
                char *end = strchr(p, '"');
                if (!end) break;
                *end = '\0';
                
                SlideEntry entry;
                entry.url = p;
                entry.isLocal = false;
                m_Playlist.push_back(entry);
                
                p = end + 1;
            }
        }
        delete[] pJson;
    }
    
    LOG_INFO("Playlist loaded: %u entries", m_Playlist.size());
}

void CSlideshow::Run()
{
    unsigned now = GetTicks();

    if (m_State == STATE_DISPLAYING) {
        // Update Ken Burns
        unsigned interval = m_pConfig->GetInterval();
        if (interval < 3) interval = 3; // Minimum 3 seconds
        
        // Convert seconds to ticks (100Hz)
        unsigned totalTicks = interval * 100;
        
        float p = (float)(now - m_nLastSwitchTime) / (float)totalTicks;
        if (p > 1.0f) {
            LoadNextImage();
            m_nLastSwitchTime = now;
            p = 0.0f;
        }
        
        m_pKenBurns->Update(p);
        m_pGfx->GetFB()->Present();
    }
}

void CSlideshow::LoadNextImage()
{
    if (m_Playlist.empty()) return;

    m_nCurrentIndex = (m_nCurrentIndex + 1) % m_Playlist.size();
    SlideEntry &entry = m_Playlist[m_nCurrentIndex];

    LOG_INFO("Showing: %s", entry.url.c_str());

    char path[128];
    if (entry.isLocal) {
        strcpy(path, entry.url.c_str());
    } else {
        // Check cache
        if (!m_pCache->GetCachedPath(entry.url.c_str(), path)) {
            // Not in cache. Try to download?
            // If we are in the main loop, we might block.
            // For now, skip or try to download synchronously (bad for UI but ok for simple).
            CHttpClient client;
            char savePath[64];
            m_pCache->GetSavePath(entry.url.c_str(), savePath);
            if (client.DownloadFile(entry.url.c_str(), savePath)) {
                strcpy(path, savePath);
            } else {
                LOG_WARN("Failed to download %s", entry.url.c_str());
                return; // Skip
            }
        }
    }

    unsigned w = m_pConfig->GetWidth();
    unsigned h = m_pConfig->GetHeight();
    if (w == 0) w = 800;
    if (h == 0) h = 480;

    // Check if buffer is allocated
    if (!m_pCurrentBuffer) {
        LOG_ERROR("Slideshow buffer not allocated, cannot load image");
        return;
    }

    if (LoadImage(path, m_pCurrentBuffer, w, h)) {
        m_pKenBurns->Init(m_pCurrentBuffer, w, h);
        m_State = STATE_DISPLAYING;
    } else {
        LOG_ERROR("Failed to load image %s", path);
    }
}
