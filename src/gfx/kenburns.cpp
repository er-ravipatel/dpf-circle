#include "kenburns.h"
#include <circle/util.h>
#include <circle/alloc.h>

// Simple random number generator
static unsigned long next = 1;
static int rand(void) {
    next = next * 1103515245 + 12345;
    return((unsigned)(next/65536) % 32768);
}

CKenBurns::CKenBurns(CGfxEngine *pGfx)
    : m_pGfx(pGfx), m_pImage(0)
{
}

void CKenBurns::Init(const u32 *pImage, unsigned srcW, unsigned srcH)
{
    m_pImage = pImage;
    m_nSrcW = srcW;
    m_nSrcH = srcH;

    // Randomize start and end viewports
    // We want to zoom in slightly (e.g. show 70-90% of image) and pan.
    
    // Helper to generate a random viewport
    unsigned fbW = m_pGfx->GetFB()->GetWidth();
    unsigned fbH = m_pGfx->GetFB()->GetHeight();
    float screenAspect = (float)fbW / (float)fbH;
    float imgAspect = (float)srcW / srcH;

    // Determine max crop width/height maintaining aspect ratio
    float cropW, cropH;
    if (imgAspect > screenAspect) {
        // Image is wider than screen
        cropH = (float)srcH;
        cropW = cropH * screenAspect;
    } else {
        // Image is taller or equal
        cropW = (float)srcW;
        cropH = cropW / screenAspect;
    }

    // Zoom factor (0.7 to 0.9)
    float zoom1 = 0.7f + (rand() % 20) / 100.0f;
    float zoom2 = 0.7f + (rand() % 20) / 100.0f;

    float w1 = cropW * zoom1;
    float h1 = cropH * zoom1;
    float w2 = cropW * zoom2;
    float h2 = cropH * zoom2;

    // Randomize position within available bounds
    // Max X offset = srcW - w1
    // Max Y offset = srcH - h1
    
    m_startW = w1;
    m_startH = h1;
    m_startX = (float)(rand() % (int)(srcW - w1 + 1));
    m_startY = (float)(rand() % (int)(srcH - h1 + 1));

    m_endW = w2;
    m_endH = h2;
    m_endX = (float)(rand() % (int)(srcW - w2 + 1));
    m_endY = (float)(rand() % (int)(srcH - h2 + 1));
}

void CKenBurns::Update(float progress)
{
    if (!m_pImage) return;

    // Interpolate
    float curX = m_startX + (m_endX - m_startX) * progress;
    float curY = m_startY + (m_endY - m_startY) * progress;
    float curW = m_startW + (m_endW - m_startW) * progress;
    float curH = m_startH + (m_endH - m_startH) * progress;

    // Draw scaled
    // We are drawing a sub-rectangle (curX, curY, curW, curH) from Source
    // To the full Screen (0, 0, 800, 480)
    
    // Since GfxEngine::BlitScaled takes integer coords, we might need a better ScaledBlit 
    // that takes source rect.
    // The current BlitScaled takes srcW/srcH (full image size) and dst rect.
    // It doesn't support source cropping.
    // I need to update GfxEngine or implement a custom loop here.
    // For performance and simplicity in this demo, I'll implement a basic loop here.
    
    // Or better, add BlitSubImageScaled to GfxEngine.
    // I'll implement the loop here to avoid changing GfxEngine header again (though I can).
    // Actually, I'll just do nearest neighbor here.
    
    u32 *pDest = m_pGfx->GetFB()->GetBackBuffer();
    unsigned fbW = m_pGfx->GetFB()->GetWidth();
    unsigned fbH = m_pGfx->GetFB()->GetHeight();
    
    unsigned srcW = m_nSrcW;
    // unsigned srcH = m_nSrcH;

    for (unsigned y = 0; y < fbH; ++y) {
        // Map y (0..fbH) to source Y (curY..curY+curH)
        float v = (float)y / fbH;
        int sy = (int)(curY + v * curH);
        
        const u32 *pSrcRow = m_pImage + sy * srcW;
        u32 *pDestRow = pDest + y * fbW;

        for (unsigned x = 0; x < fbW; ++x) {
            float u = (float)x / fbW;
            int sx = (int)(curX + u * curW);
            
            pDestRow[x] = pSrcRow[sx];
        }
    }
}
