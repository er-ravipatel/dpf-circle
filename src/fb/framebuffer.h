#ifndef _FRAMEBUFFER_H_
#define _FRAMEBUFFER_H_

#include <circle/screendevice.h>
#include <circle/types.h>

#define SCREEN_DEPTH  32

class CFramebuffer {
public:
    CFramebuffer(CScreenDevice *pScreen);
    ~CFramebuffer();

    bool Initialize();

    // Get the backbuffer pointer for drawing
    u32 *GetBackBuffer() { return m_pBackBuffer; }

    // Present the backbuffer to the screen (swap)
    void Present();

    unsigned GetWidth() const { return m_nWidth; }
    unsigned GetHeight() const { return m_nHeight; }

private:
    CScreenDevice *m_pScreen;
    u32 *m_pBackBuffer;
    unsigned m_nWidth;
    unsigned m_nHeight;
    unsigned m_nPitch; // in bytes
};

#endif
