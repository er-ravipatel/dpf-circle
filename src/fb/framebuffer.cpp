#include "framebuffer.h"
#include <circle/alloc.h>
#include <circle/util.h>
#include "../platform/logger.h"

CFramebuffer::CFramebuffer(CScreenDevice *pScreen)
    : m_pScreen(pScreen), m_pBackBuffer(0), m_nWidth(0), m_nHeight(0), m_nPitch(0)
{
}

CFramebuffer::~CFramebuffer()
{
    if (m_pBackBuffer) {
        delete[] m_pBackBuffer;
    }
}

bool CFramebuffer::Initialize()
{
    LOG_INFO("Initializing Framebuffer %ux%u...", m_nWidth, m_nHeight);

    // Initialize screen device (Circle handles mailbox calls)
    // Note: In Circle, CScreenDevice is usually initialized by the kernel or passed in.
    // We assume it's already constructed but maybe not initialized.
    // If using CScreenDevice, we usually don't need to call Initialize() if the kernel does it,
    // but let's assume we need to ensure mode.
    
    // For simplicity, we assume the kernel sets up the screen device or we rely on default boot config.
    // We just need to get the buffer info.
    
    m_nWidth = m_pScreen->GetWidth();
    m_nHeight = m_pScreen->GetHeight();
    m_nPitch = m_pScreen->GetPitch();

    // Check if resolution is valid
    if (m_nWidth == 0 || m_nHeight == 0) {
        LOG_ERROR("Invalid screen resolution: %ux%u", m_nWidth, m_nHeight);
        return false;
    }

    // Allocate backbuffer in RAM
    unsigned long memRequired = (unsigned long)m_nWidth * m_nHeight * 4;
    unsigned long memMB = memRequired / (1024 * 1024);
    
    LOG_INFO("Allocating framebuffer: %ux%u (%lu MB)", m_nWidth, m_nHeight, memMB);
    
    m_pBackBuffer = new(std::nothrow) u32[m_nWidth * m_nHeight];
    if (!m_pBackBuffer) {
        LOG_ERROR("Failed to allocate %lu MB for backbuffer", memMB);
        return false;
    }

    // Clear backbuffer
    memset(m_pBackBuffer, 0, m_nWidth * m_nHeight * 4);

    LOG_INFO("Framebuffer initialized. Pitch: %u", m_nPitch);
    return true;
}

void CFramebuffer::Present()
{
    // Copy backbuffer to frontbuffer (screen)
    // This is a software copy. For better performance, we could use DMA, but CPU copy is fine for this resolution on Pi Zero 2 (A53).
    
    u8 *pDest = (u8 *)m_pScreen->GetBuffer();
    u8 *pSrc = (u8 *)m_pBackBuffer;
    
    // If pitch matches width * 4, we can do a single copy
    if (m_nPitch == m_nWidth * 4) {
        memcpy(pDest, pSrc, m_nWidth * m_nHeight * 4);
    } else {
        // Copy row by row
        for (unsigned y = 0; y < m_nHeight; ++y) {
            memcpy(pDest, pSrc, m_nWidth * 4);
            pDest += m_nPitch;
            pSrc += m_nWidth * 4;
        }
    }
}
