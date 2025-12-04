#include "gfx_engine.h"
#include <circle/util.h>
#include "osd.h" // Font data

CGfxEngine::CGfxEngine(CFramebuffer *pFB)
    : m_pFB(pFB)
{
}

void CGfxEngine::Clear(u32 color)
{
    u32 *pBuf = m_pFB->GetBackBuffer();
    unsigned count = m_pFB->GetWidth() * m_pFB->GetHeight();
    
    // Optimization for black/white
    if (sizeof(u32) == sizeof(unsigned long) && (color == 0 || color == 0xFFFFFFFF)) {
         memset(pBuf, color, count * 4);
    } else {
        for (unsigned i = 0; i < count; ++i) {
            pBuf[i] = color;
        }
    }
}

void CGfxEngine::Blit(const u32 *pImage, unsigned width, unsigned height, int x, int y)
{
    u32 *pDest = m_pFB->GetBackBuffer();
    unsigned fbW = m_pFB->GetWidth();
    unsigned fbH = m_pFB->GetHeight();

    // Clipping
    if (x >= (int)fbW || y >= (int)fbH) return;
    
    int startX = x < 0 ? 0 : x;
    int startY = y < 0 ? 0 : y;
    int endX = (x + width) > fbW ? fbW : (x + width);
    int endY = (y + height) > fbH ? fbH : (y + height);
    
    int drawW = endX - startX;
    int drawH = endY - startY;
    
    if (drawW <= 0 || drawH <= 0) return;

    int srcOffX = startX - x;
    int srcOffY = startY - y;

    for (int row = 0; row < drawH; ++row) {
        const u32 *pS = pImage + (srcOffY + row) * width + srcOffX;
        u32 *pD = pDest + (startY + row) * fbW + startX;
        memcpy(pD, pS, drawW * 4);
    }
}

void CGfxEngine::BlitScaled(const u32 *pImage, unsigned srcW, unsigned srcH, int dstX, int dstY, unsigned dstW, unsigned dstH)
{
    // Nearest neighbor scaling
    u32 *pDest = m_pFB->GetBackBuffer();
    unsigned fbW = m_pFB->GetWidth();
    unsigned fbH = m_pFB->GetHeight();

    // Simple implementation without complex clipping for now
    // Assumes dst is within screen or handles it simply
    
    for (unsigned dy = 0; dy < dstH; ++dy) {
        int py = dstY + dy;
        if (py < 0 || py >= (int)fbH) continue;

        unsigned sy = (dy * srcH) / dstH;
        const u32 *pSrcRow = pImage + sy * srcW;
        u32 *pDestRow = pDest + py * fbW;

        for (unsigned dx = 0; dx < dstW; ++dx) {
            int px = dstX + dx;
            if (px < 0 || px >= (int)fbW) continue;

            unsigned sx = (dx * srcW) / dstW;
            pDestRow[px] = pSrcRow[sx];
        }
    }
}

void CGfxEngine::BlendImage(const u32 *pNewImage, unsigned alpha)
{
    // Alpha blend pNewImage over current backbuffer content
    // This assumes pNewImage is full screen size (800x480)
    // Alpha 0 = Keep current, 255 = Replace with new
    
    if (alpha == 0) return;
    if (alpha >= 255) {
        memcpy(m_pFB->GetBackBuffer(), pNewImage, m_pFB->GetWidth() * m_pFB->GetHeight() * 4);
        return;
    }

    u32 *pDest = m_pFB->GetBackBuffer();
    unsigned count = m_pFB->GetWidth() * m_pFB->GetHeight();
    
    unsigned invAlpha = 255 - alpha;

    for (unsigned i = 0; i < count; ++i) {
        u32 c1 = pDest[i];
        u32 c2 = pNewImage[i];

        u32 r = ((c1 & 0xFF) * invAlpha + (c2 & 0xFF) * alpha) >> 8;
        u32 g = (((c1 >> 8) & 0xFF) * invAlpha + ((c2 >> 8) & 0xFF) * alpha) >> 8;
        u32 b = (((c1 >> 16) & 0xFF) * invAlpha + ((c2 >> 16) & 0xFF) * alpha) >> 8;
        
        pDest[i] = (0xFF << 24) | (b << 16) | (g << 8) | r;
    }
}

void CGfxEngine::DrawString(int x, int y, const char *pString, u32 color)
{
    // Simple 8x8 font drawing
    // We need a font definition. Using a placeholder or simple loop if font data is available.
    // For this task, I'll assume a simple external font array or implement a very basic one.
    // See osd.cpp for font data.
    
    while (*pString) {
        DrawChar(x, y, *pString, color, m_pFB->GetBackBuffer(), m_pFB->GetWidth());
        x += 8;
        pString++;
    }
}
