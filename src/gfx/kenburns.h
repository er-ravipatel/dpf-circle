#ifndef _KENBURNS_H_
#define _KENBURNS_H_

#include "gfx_engine.h"

class CKenBurns {
public:
    CKenBurns(CGfxEngine *pGfx);

    // Initialize a Ken Burns effect for an image
    // pImage: Source image (must be kept alive)
    // srcW, srcH: Source dimensions
    void Init(const u32 *pImage, unsigned srcW, unsigned srcH);

    // Update and draw the next frame
    // progress: 0.0 to 1.0
    void Update(float progress);

private:
    CGfxEngine *m_pGfx;
    const u32 *m_pImage;
    unsigned m_nSrcW;
    unsigned m_nSrcH;

    // Start/End viewports (x, y, w, h)
    float m_startX, m_startY, m_startW, m_startH;
    float m_endX, m_endY, m_endW, m_endH;
};

#endif
