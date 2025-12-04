#include "display_detect.h"
#include "logger.h"
#include <circle/util.h>
#include <string.h>

CDisplayDetect::CDisplayDetect()
    : m_nResolutionCount(0), m_nPreferredWidth(0), m_nPreferredHeight(0), m_bDetected(false)
{
    memset(m_Resolutions, 0, sizeof(m_Resolutions));
}

bool CDisplayDetect::DetectDisplay()
{
    LOG_INFO("Attempting to detect display via EDID...");
    
    u8 edidBuffer[256];
    memset(edidBuffer, 0, sizeof(edidBuffer));
    
    // Attempt to read EDID
    if (!ReadEDID(edidBuffer, sizeof(edidBuffer))) {
        LOG_WARN("Failed to read EDID from display");
        return false;
    }
    
    // Parse EDID data
    if (!ParseEDID(edidBuffer, sizeof(edidBuffer))) {
        LOG_ERROR("Failed to parse EDID data");
        return false;
    }
    
    m_bDetected = true;
    LOG_INFO("Display detected: Preferred resolution %ux%u", m_nPreferredWidth, m_nPreferredHeight);
    return true;
}

bool CDisplayDetect::ReadEDID(u8 *pBuffer, unsigned bufferSize)
{
    // NOTE: This is a placeholder implementation
    // Real implementation would require:
    // 1. I2C communication with display (address 0x50)
    // 2. Reading 128 or 256 bytes of EDID data
    // 3. Circle doesn't have built-in EDID reading, would need custom I2C driver
    
    LOG_WARN("EDID reading not implemented - requires I2C driver");
    LOG_INFO("Using fallback: assuming common resolutions are supported");
    
    // Fallback: populate with common resolutions
    m_nResolutionCount = 4;
    
    m_Resolutions[0] = {800, 480, 60, false};
    m_Resolutions[1] = {1024, 600, 60, false};
    m_Resolutions[2] = {1280, 720, 60, false};
    m_Resolutions[3] = {1920, 1080, 60, true}; // Mark 1080p as preferred
    
    m_nPreferredWidth = 1920;
    m_nPreferredHeight = 1080;
    
    return true; // Return true for fallback mode
}

bool CDisplayDetect::ParseEDID(const u8 *pEDID, unsigned size)
{
    // EDID parsing would involve:
    // 1. Verify EDID header (00 FF FF FF FF FF FF 00)
    // 2. Extract manufacturer ID
    // 3. Parse detailed timing descriptors
    // 4. Extract preferred timing mode
    // 5. Parse extension blocks if present
    
    // For now, we use the fallback data populated in ReadEDID
    LOG_INFO("EDID parsing using fallback data");
    return true;
}

bool CDisplayDetect::GetPreferredResolution(unsigned &width, unsigned &height)
{
    if (!m_bDetected && !DetectDisplay()) {
        return false;
    }
    
    width = m_nPreferredWidth;
    height = m_nPreferredHeight;
    return true;
}

unsigned CDisplayDetect::GetSupportedResolutions(DisplayResolution *pResolutions, unsigned maxCount)
{
    if (!m_bDetected && !DetectDisplay()) {
        return 0;
    }
    
    unsigned count = m_nResolutionCount < maxCount ? m_nResolutionCount : maxCount;
    memcpy(pResolutions, m_Resolutions, count * sizeof(DisplayResolution));
    return count;
}

bool CDisplayDetect::IsResolutionSupported(unsigned width, unsigned height)
{
    if (!m_bDetected && !DetectDisplay()) {
        // If detection fails, assume common resolutions are supported
        if ((width == 800 && height == 480) ||
            (width == 1024 && height == 600) ||
            (width == 1280 && height == 720) ||
            (width == 1920 && height == 1080)) {
            return true;
        }
        return false;
    }
    
    for (unsigned i = 0; i < m_nResolutionCount; ++i) {
        if (m_Resolutions[i].width == width && m_Resolutions[i].height == height) {
            return true;
        }
    }
    
    return false;
}
