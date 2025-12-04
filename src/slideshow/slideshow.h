#ifndef _SLIDESHOW_H_
#define _SLIDESHOW_H_

#include "../gfx/gfx_engine.h"
#include "../gfx/kenburns.h"
#include "../config/config_manager.h"
#include "../cache/cache_manager.h"
#include "../net/http_client.h"

#include <vector>
#include <string>

struct SlideEntry {
    std::string url;
    std::string title;
    bool isLocal;
};

class CSlideshow {
public:
    CSlideshow(CGfxEngine *pGfx, CConfigManager *pConfig, CCacheManager *pCache);
    
    void Start();
    void Run(); // Called periodically

    void LoadPlaylist();

private:
    void LoadNextImage();
    
    CGfxEngine *m_pGfx;
    CConfigManager *m_pConfig;
    CCacheManager *m_pCache;
    CKenBurns *m_pKenBurns;

    std::vector<SlideEntry> m_Playlist;
    unsigned m_nCurrentIndex;
    
    u32 *m_pCurrentBuffer; // Holds current image data
    unsigned m_nCurrentW, m_nCurrentH;

    unsigned m_nLastSwitchTime;
    
    enum State {
        STATE_LOADING,
        STATE_DISPLAYING,
        STATE_TRANSITION
    } m_State;
};

#endif
