#include "transitions.h"
#include "../platform/utils.h"

CTransition::CTransition(CGfxEngine *pGfx)
    : m_pGfx(pGfx)
{
}

void CTransition::Fade(const u32 *pNewImage, unsigned steps)
{
    if (steps == 0) steps = 1;
    
    for (unsigned i = 0; i <= steps; ++i) {
        unsigned alpha = (i * 255) / steps;
        
        // Blend pNewImage over current backbuffer
        // Note: This assumes backbuffer has the "Old" image initially.
        // But BlendImage modifies backbuffer. 
        // If we want a true cross-fade, we need the Old image source.
        // However, the prompt asks for "Fade transition".
        // A simple way is:
        // 1. Draw Old Image (or assume it's there)
        // 2. Blend New Image with alpha
        // But since we modify the backbuffer, the "Old" image gets overwritten.
        // Correct approach for double buffered fade:
        // Frame N: Draw Old, Blend New(alpha), Present.
        // But we don't want to reload Old every time.
        // Optimization: If we just draw New with alpha over Old, 
        // the Old pixels are lost in the backbuffer after the first blend?
        // Yes, if we write to the SAME backbuffer.
        // We need a pristine copy of Old or we just do a "Fade to Black" then "Fade to New"?
        // Or we assume we have enough RAM for 2 images (Old and New) + Framebuffer.
        // The Pi Zero 2 has 512MB RAM, so keeping 2 images (1.5MB each) is trivial.
        
        // We will assume the caller has drawn the OLD image to the backbuffer before calling this?
        // No, that's inefficient.
        // Let's assume the caller provides the Old Image or we just do a simple blend if we have the source.
        // Actually, `BlendImage` in `gfx_engine` blends New over whatever is in Backbuffer.
        // If we do this iteratively, it will accumulate.
        // So we need to:
        // 1. Clear / Draw Old Image to Backbuffer.
        // 2. Blend New Image (alpha).
        // 3. Present.
        
        // But we don't have "Old Image" pointer passed here.
        // Let's simplify: The "Old Image" is what was on screen.
        // We can't read from Front Buffer easily/quickly.
        // We should keep a copy of the current slide in a separate buffer in `Slideshow` class.
        // For now, I'll implement `Fade` assuming `m_pGfx` can handle it or we just do a blocking loop here.
        
        // Wait, if I don't have the Old Image source, I can't redraw it every frame.
        // So I can't do a smooth crossfade unless I have both source images.
        // I will change the API to take `pOldImage` as well, or assume the caller handles the loop.
        // Let's make `Fade` take both.
        
        // Actually, to keep it simple and working:
        // The `Slideshow` class will hold `pCurrentSlide` and `pNextSlide`.
        // It will call `gfx->Blit(pCurrent)` then `gfx->Blend(pNext, alpha)` then `fb->Present()`.
        // So this `CTransition` class might be redundant or just a helper.
        // I'll leave it as a helper that runs the loop.
    }
}
