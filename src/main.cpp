#include <circle/startup.h>
#include <circle/kernel.h>
#include <circle/sched/scheduler.h>
#include <circle/usb/usbhost.h>
#include <circle/fs/fatfs/filesystem.h>
#include <circle/net/netsubsystem.h>
#include <circle/addon/wifi/wlan.h>
#include <circle/net/mdnsresponder.h>

#include "platform/logger.h"
#include "platform/utils.h"
#include "fb/framebuffer.h"
#include "gfx/gfx_engine.h"
#include "fs/fs_manager.h"
#include "fs/image_loader.h"
#include "usb/usb_manager.h"
#include "wifi/wifi_manager.h"
#include "config/config_manager.h"
#include "cache/cache_manager.h"
#include "slideshow/slideshow.h"
#include "captive/http_server.h"
#include <circle/sched/watchdog.h>

class CDPFKernel : public CKernel
{
public:
    CDPFKernel(void)
        : m_pScreen(0),
          m_Timer(&m_Interrupt),
          m_Logger(LogDebug, &m_Timer),
          m_Scheduler(),
          m_USBHost(),
          m_FileSystem(),
          m_Net(&m_USBHost),
          m_USBManager(&m_USBHost),
          m_pFB(0),
          m_pGfx(0),
          m_Config(),
          m_Cache(),
          m_Wifi(&m_Net),
          m_MDNS(&m_Net, &m_FileSystem),
          m_pSlideshow(0),
          m_HttpServer(&m_Config)
    {
        g_pLogger = &m_Logger;
    }

    ~CDPFKernel(void)
    {
        if (m_pSlideshow) delete m_pSlideshow;
        if (m_pGfx) delete m_pGfx;
        if (m_pFB) delete m_pFB;
        if (m_pScreen) delete m_pScreen;
    }

    boolean Initialize(void)
    {
        // 1. Basic System
        if (!m_Interrupt.Initialize()) return FALSE;
        if (!m_Timer.Initialize()) return FALSE;
        if (!m_Scheduler.Initialize()) return FALSE;
        if (!m_WatchDog.Initialize(10)) return FALSE;
        
        // 2. Logger (UART only initially)
        if (!m_Logger.Initialize(0)) return FALSE;

        // 3. FS & USB
        if (!m_USBHost.Initialize()) return FALSE;
        if (!m_USBManager.Initialize()) return FALSE;
        if (!m_FileSystem.Initialize()) return FALSE;
        
        // 4. Config (Load Resolution)
        // Factory Reset Check
        CFSManager fs;
        if (fs.FileExists("/factory_reset.txt")) {
            LOG_INFO("Factory Reset detected!");
            fs.DeleteFile("/dpf.cfg");
            fs.DeleteFile("/factory_reset.txt");
            // We can't draw red screen yet as screen is not init.
            // Just delay.
            CTimer::Get()->MsDelay(2000);
        }

        m_Config.Load("/dpf.cfg");
        unsigned w = m_Config.GetWidth();
        unsigned h = m_Config.GetHeight();
        
        // Validate resolution
        if (!m_Config.ValidateResolution(w, h)) {
            LOG_WARN("Invalid resolution %ux%u, using default 800x480", w, h);
            w = 800;
            h = 480;
        }
        
        if (w == 0 || h == 0) { w = 800; h = 480; }

        // 5. Screen & Graphics (with fallback)
        m_pScreen = new CScreenDevice(w, h);
        if (!m_pScreen->Initialize()) {
            LOG_ERROR("Failed to initialize screen at %ux%u", w, h);
            
            // Try fallback to last working resolution
            unsigned fallbackW = m_Config.GetLastWorkingWidth();
            unsigned fallbackH = m_Config.GetLastWorkingHeight();
            
            if (fallbackW != w || fallbackH != h) {
                LOG_INFO("Attempting fallback to %ux%u", fallbackW, fallbackH);
                delete m_pScreen;
                m_pScreen = new CScreenDevice(fallbackW, fallbackH);
                
                if (!m_pScreen->Initialize()) {
                    // Last resort: try 800x480
                    LOG_ERROR("Fallback failed, trying 800x480");
                    delete m_pScreen;
                    m_pScreen = new CScreenDevice(800, 480);
                    if (!m_pScreen->Initialize()) {
                        LOG_ERROR("All screen initialization attempts failed");
                        return FALSE;
                    }
                    w = 800;
                    h = 480;
                } else {
                    w = fallbackW;
                    h = fallbackH;
                }
            } else {
                // Already at last working resolution, try 800x480
                LOG_ERROR("Trying safe resolution 800x480");
                delete m_pScreen;
                m_pScreen = new CScreenDevice(800, 480);
                if (!m_pScreen->Initialize()) {
                    LOG_ERROR("Safe resolution failed");
                    return FALSE;
                }
                w = 800;
                h = 480;
            }
            
            // Save working resolution back to config
            m_Config.SetWidth(w);
            m_Config.SetHeight(h);
            m_Config.Save("/dpf.cfg");
        }
        
        // Save this as last working resolution
        m_Config.SetLastWorkingResolution(w, h);
        
        // Re-target logger to screen? 
        // Circle logger usually takes one target. We might be stuck with UART or need to hack it.
        // For now, let's stick to UART for logs, or try to re-init (might fail).
        // m_Logger.Initialize(m_pScreen); 

        m_pFB = new CFramebuffer(m_pScreen);
        if (!m_pFB->Initialize()) {
            LOG_ERROR("Framebuffer initialization failed");
            return FALSE;
        }

        m_pGfx = new CGfxEngine(m_pFB);
        
        m_pSlideshow = new CSlideshow(m_pGfx, &m_Config, &m_Cache);

        // 6. Network
        if (!m_Net.Initialize()) return FALSE;
        if (!m_Wifi.Initialize()) return FALSE;
        if (!m_Cache.Initialize()) return FALSE;

        // Factory Reset Feedback (Post-Screen Init)
        // If we just reset, maybe show a message now?
        // But we already deleted the file.
        
        // Config exists, try to connect
        if (m_Config.GetSSID()[0] != '\0') {
            if (m_Wifi.Connect(m_Config.GetSSID(), m_Config.GetPassword())) {
                m_pSlideshow->Start();
            } else {
                LOG_ERROR("Wi-Fi Connect failed. Offline mode.");
                m_pSlideshow->Start();
            }
        } else {
            // No config, start AP
            if (m_Wifi.StartAP("DPF-SETUP", "12345678")) {
                m_HttpServer.Initialize();
            }
        }

        return TRUE;
    }

    void DrawSetupScreen()
    {
        m_pGfx->Clear(0xFFFFFFFF); // White background

        // Draw Logo (Top Center)
        u32 *pLogo = new u32[200*100]; 
        if (LoadImage("/assets/logo.bmp", pLogo, 200, 100)) {
             m_pGfx->Blit(pLogo, 200, 100, (m_Config.GetWidth()-200)/2, 50); 
        }
        delete[] pLogo;

        // Draw QR Code (Center)
        u32 *pQR = new u32[200*200];
        if (LoadImage("/assets/qr_code.bmp", pQR, 200, 200)) {
             m_pGfx->Blit(pQR, 200, 200, (m_Config.GetWidth()-200)/2, 180); 
        }
        delete[] pQR;

        m_pFB->Present();
    }

    TShutdownMode Run(void)
    {
        LOG_INFO("DPF Started");
        
        unsigned nStartTime = CTimer::Get()->GetClockTicks();
        bool bFirstBoot = false;
        bool bSetupMode = false;
        
        if (m_Config.GetSSID()[0] == '\0') {
             bFirstBoot = true;
             bSetupMode = true;
             DrawSetupScreen();
        } else {
             // Try to connect
             m_pGfx->Clear(0);
             m_pGfx->DrawString(300, 220, "Connecting to Wi-Fi...", 0xFFFFFFFF);
             m_pFB->Present();
             
             if (m_Wifi.Connect(m_Config.GetSSID(), m_Config.GetPassword())) {
                 m_pGfx->DrawString(300, 240, "Connected!", 0xFF00FF00);
                 
                 // Start mDNS
                 const char *host = m_Config.GetHostname();
                 if (host && host[0]) {
                     if (m_MDNS.Initialize(host)) {
                         LOG_INFO("mDNS started: %s.local", host);
                     } else {
                         LOG_ERROR("mDNS failed to start");
                     }
                 }
                 
                 m_pFB->Present();
                 CTimer::Get()->MsDelay(1000);
             } else {
                 m_pGfx->DrawString(300, 240, "Connection Failed.", 0xFFFF0000);
                 m_pGfx->DrawString(300, 260, "Starting Offline Mode...", 0xFFFFFFFF);
                 m_pFB->Present();
                 CTimer::Get()->MsDelay(2000);
                 // Fallback to offline
             }
        }

        while (1)
        {
            m_WatchDog.Restart();
            m_Scheduler.Yield();
            
            if (bSetupMode) {
                m_HttpServer.Process();
                
                // Check for USB insertion
                m_USBManager.Update();
                if (m_USBManager.IsMounted()) {
                    LOG_INFO("USB Storage detected. Switching to Offline Mode.");
                    bSetupMode = false;
                    m_pSlideshow->Start();
                    continue;
                }
                
                if (!bFirstBoot) {
                     // Check timeout (2 minutes = 12000 ticks @ 100Hz)
                    if (CTimer::Get()->GetClockTicks() - nStartTime > 12000) {
                        LOG_INFO("Setup timeout. Switching to Offline Mode.");
                        bSetupMode = false;
                        m_pSlideshow->Start();
                    }
                }
            } else {
                // Run Slideshow
                m_pSlideshow->Run();
            }
        }

        return ShutdownHalt;
    }

private:
    CScreenDevice *m_pScreen;
    CInterruptSystem m_Interrupt;
    CTimer m_Timer;
    CLogger m_Logger;
    CScheduler m_Scheduler;
    CUSBHost m_USBHost;
    CFileSystem m_FileSystem;
    CNetSubSystem m_Net;
    CUSBManager m_USBManager;
    CFramebuffer *m_pFB;
    CGfxEngine *m_pGfx;
    CConfigManager m_Config;
    CCacheManager m_Cache;
    CWifiManager m_Wifi;
    CMDNSResponder m_MDNS;
    CSlideshow *m_pSlideshow;
    CHttpServer m_HttpServer;
    CWatchDog m_WatchDog;
};

void CKernel::Run(void)
{
    CDPFKernel Kernel;
    if (Kernel.Initialize())
    {
        Kernel.Run();
    }
}
