#ifndef _GFX_ENGINE_H_
#define _GFX_ENGINE_H_

#include <circle/types.h>
#include "../fb/framebuffer.h"

// Color helper (AABBGGRR for 32-bit)
#define RGB(r, g, b)  ((0xFF << 24) | ((b) << 16) | ((g) << 8) | (r))
#define RGBA(r, g, b, a) (((a) << 24) | ((b) << 16) | ((g) << 8) | (r))

class CGfxEngine {
public:
    CGfxEngine(CFramebuffer *pFB);

    void Clear(u32 color);
    
    // Blit entire image to screen
    void Blit(const u32 *pImage, unsigned width, unsigned height, int x, int y);

    // Blit with scaling (Nearest Neighbor for simplicity, or Bilinear if performance allows)
    void BlitScaled(const u32 *pImage, unsigned srcW, unsigned srcH, int dstX, int dstY, unsigned dstW, unsigned dstH);

    // Draw text (simple bitmap font)
    void DrawString(int x, int y, const char *pString, u32 color);

    // Fade blend: Blend current backbuffer with new image
    // alpha: 0 (keep current) to 255 (full new image)
    void BlendImage(const u32 *pNewImage, unsigned alpha);

    // Get framebuffer (for direct access)
    CFramebuffer *GetFB() { return m_pFB; }

private:
    CFramebuffer *m_pFB;
};

#endif
