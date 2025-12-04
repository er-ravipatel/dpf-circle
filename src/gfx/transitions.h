#ifndef _TRANSITIONS_H_
#define _TRANSITIONS_H_

#include "gfx_engine.h"

class CTransition {
public:
    CTransition(CGfxEngine *pGfx);
    
    // Run fade transition
    // pOldImage: Image currently on screen (optional, if we just blend)
    // pNewImage: Image to show
    void Fade(const u32 *pNewImage, unsigned steps = 32);

private:
    CGfxEngine *m_pGfx;
};

#endif
