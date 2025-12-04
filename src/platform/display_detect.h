#ifndef _DISPLAY_DETECT_H_
#define _DISPLAY_DETECT_H_

#include <circle/types.h>

// Display resolution structure
struct DisplayResolution {
    unsigned width;
    unsigned height;
    unsigned refreshRate;
    bool isPreferred;
};

class CDisplayDetect {
public:
    CDisplayDetect();
    
    // Attempt to detect display via EDID
    bool DetectDisplay();
    
    // Get preferred resolution
    bool GetPreferredResolution(unsigned &width, unsigned &height);
    
    // Get all supported resolutions
    unsigned GetSupportedResolutions(DisplayResolution *pResolutions, unsigned maxCount);
    
    // Check if a specific resolution is supported
    bool IsResolutionSupported(unsigned width, unsigned height);
    
private:
    bool ReadEDID(u8 *pBuffer, unsigned bufferSize);
    bool ParseEDID(const u8 *pEDID, unsigned size);
    
    DisplayResolution m_Resolutions[16];
    unsigned m_nResolutionCount;
    unsigned m_nPreferredWidth;
    unsigned m_nPreferredHeight;
    bool m_bDetected;
};

#endif
