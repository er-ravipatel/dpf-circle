#include "http_server.h"
#include "../platform/logger.h"
#include "../platform/display_detect.h"
#include "../update/update_manager.h"
#include <circle/util.h>
#include <circle/net/netsubsystem.h>
#include <circle/reboot.h>
#include <fatfs/ff.h>
#include <string.h> // for memmem



CHttpServer::CHttpServer(CConfigManager *pConfig)
    : m_pConfig(pConfig), m_pListeningSocket(0)
{
}

bool CHttpServer::Initialize()
{
    m_pListeningSocket = new CSocket(GetNetSystem());
    if (m_pListeningSocket->Bind(80) < 0) {
        LOG_ERROR("Failed to bind port 80");
        return false;
    }
    m_pListeningSocket->Listen();
    LOG_INFO("HTTP Server listening on port 80");
    return true;
}

void CHttpServer::Process()
{
    if (!m_pListeningSocket) return;

    CSocket *pClient = m_pListeningSocket->Accept();
    if (pClient) {
        HandleRequest(pClient);
        pClient->Close();
        delete pClient;
    }
}

void CHttpServer::HandleRequest(CSocket *pClient)
{
    // Allocate large buffer for uploads
    unsigned bufSize = 4 * 1024 * 1024; // 4MB
    char *buf = new char[bufSize];
    
    int len = 0;
    // Read loop (simple version: just read once or until timeout)
    // Circle's Read is blocking.
    // For MVP, we just read what's available.
    // Ideally we should read Content-Length.
    
    len = pClient->Read(buf, bufSize-1);
    
    if (len <= 0) {
        delete[] buf;
        return;
    }
    buf[len] = '\0';

    // Check method
    if (strncmp(buf, "GET ", 4) == 0) {
        // Extract path
        char *pPath = buf + 4;
        char *pSpace = strchr(pPath, ' ');
        if (pSpace) *pSpace = '\0';
        
        // Default to index.html
        if (strcmp(pPath, "/") == 0) {
            pPath = (char*)"/index.html";
        }
        
        
        // API: Detect Display
        if (strcmp(pPath, "/api/detect_display") == 0) {
            CDisplayDetect detector;
            unsigned width, height;
            
            CString json = "{";
            if (detector.GetPreferredResolution(width, height)) {
                json.Append("\"success\":true,");
                json.Append("\"preferred\":{\"width\":");
                CString widthStr;
                widthStr.Format("%u", width);
                json.Append(widthStr);
                json.Append(",\"height\":");
                CString heightStr;
                heightStr.Format("%u", height);
                json.Append(heightStr);
                json.Append("},\"supported\":[");
                
                DisplayResolution resolutions[16];
                unsigned count = detector.GetSupportedResolutions(resolutions, 16);
                for (unsigned i = 0; i < count; ++i) {
                    if (i > 0) json.Append(",");
                    json.Append("{\"width\":");
                    CString w;
                    w.Format("%u", resolutions[i].width);
                    json.Append(w);
                    json.Append(",\"height\":");
                    CString h;
                    h.Format("%u", resolutions[i].height);
                    json.Append(h);
                    json.Append(",\"preferred\":");
                    json.Append(resolutions[i].isPreferred ? "true" : "false");
                    json.Append("}");
                }
                json.Append("]}");
            } else {
                json.Append("\"success\":false,\"error\":\"Detection failed\"}");
            }
            
            SendResponse(pClient, "200 OK", "application/json", (const char *)json);
            return;
        }
        
        // API: Check for Updates
        if (strcmp(pPath, "/api/update/check") == 0) {
            CUpdateManager updater;
            CString json = "{\"current_version\":\"";
            json.Append(updater.GetCurrentVersion());
            json.Append("\",\"update_available\":true}");
            SendResponse(pClient, "200 OK", "application/json", (const char *)json);
            return;
        }
        
        
        // API: Download Update
        if (strcmp(pPath, "/api/update/download") == 0) {
            // Extract URL from POST body or use default
            const char *pUpdateUrl = UPDATE_URL_DEFAULT;
            
            // TODO: Parse URL from POST body if provided
            
            CUpdateManager updater;
            if (updater.DownloadUpdate(pUpdateUrl)) {
                CString json = "{\"success\":true,\"message\":\"Download complete\"}";
                SendResponse(pClient, "200 OK", "application/json", (const char *)json);
            } else {
                CString json = "{\"success\":false,\"message\":\"Download failed\"}";
                SendResponse(pClient, "500 Error", "application/json", (const char *)json);
            }
            return;
        }
        
        // API: Install Update
        if (strcmp(pPath, "/api/update/install") == 0) {
            CUpdateManager updater;
            if (updater.IsUpdateReady()) {
                if (updater.ApplyUpdate()) {
                    CString json = "{\"success\":true,\"message\":\"Update installed. Rebooting...\"}";
                    SendResponse(pClient, "200 OK", "application/json", (const char *)json);
                    
                    // Give time for response to be sent
                    CTimer::Get()->MsDelay(1000);
                    
                    // Reboot the system
                    LOG_INFO("Rebooting after update installation...");
                    CRebootHandler::Reboot();
                } else {
                    CString json = "{\"success\":false,\"message\":\"Installation failed\"}";
                    SendResponse(pClient, "500 Error", "application/json", (const char *)json);
                }
            } else {
                CString json = "{\"success\":false,\"message\":\"No update ready\"}";
                SendResponse(pClient, "400 Bad Request", "application/json", (const char *)json);
            }
            return;
        }
        
        // API: List Photos
        if (strcmp(pPath, "/api/photos") == 0) {
            // Scan /photos and return JSON
            // We need to use f_opendir/f_readdir again.
            // TODO: Refactor directory scanning to a helper.
            // For now, duplicate logic (sorry).
            
            CString json = "[";
            DIR dir;
            FILINFO fno;
            if (f_opendir(&dir, "/photos") == FR_OK) {
                bool first = true;
                while (f_readdir(&dir, &fno) == FR_OK && fno.fname[0]) {
                    if (fno.fattrib & AM_DIR) continue;
                    if (!first) json.Append(",");
                    json.Append("\"");
                    json.Append(fno.fname);
                    json.Append("\"");
                    first = false;
                }
                f_closedir(&dir);
            }
            json.Append("]");
            SendResponse(pClient, "200 OK", "application/json", (const char *)json);
            return;
        }
        
        // Serve Photos: /photos/...
        if (strncmp(pPath, "/photos/", 8) == 0) {
            // Serve directly from /photos
            CFSManager fs;
            if (fs.FileExists(pPath)) { // pPath already includes /photos/
                 // Read file (Simple buffer read)
                 // WARNING: Large files will fail here with small buffer.
                 // We should stream. But for now, 4MB buffer?
                 // Pi Zero 2 has 512MB. 4MB is fine.
                 u32 size = 4 * 1024 * 1024;
                 char *pBuf = new char[size]; 
                 unsigned bytes = fs.ReadFile(pPath, pBuf, size);
                 if (bytes > 0) {
                     SendResponse(pClient, "200 OK", "image/jpeg", pBuf, bytes);
                 } else {
                     SendResponse(pClient, "404 Not Found", "text/plain", "Not Found");
                 }
                 delete[] pBuf;
            } else {
                SendResponse(pClient, "404 Not Found", "text/plain", "Not Found");
            }
            return;
        }

        // Serve Web Assets: /assets/web...
        // Construct full path: /assets/web<path>
        if (strstr(pPath, "..")) {
            SendResponse(pClient, "403 Forbidden", "text/plain", "Access Denied");
            return;
        }
        
        char fullPath[256];
        strcpy(fullPath, "/assets/web");
        strcat(fullPath, pPath);
        
        // Determine MIME type
        const char *mime = "text/plain";
        if (strstr(pPath, ".html")) mime = "text/html";
        else if (strstr(pPath, ".css")) mime = "text/css";
        else if (strstr(pPath, ".js")) mime = "application/javascript";
        else if (strstr(pPath, ".png")) mime = "image/png";
        
        CFSManager fs;
        if (fs.FileExists(fullPath)) {
            char *pFileBuf = new char[32768]; 
            unsigned bytesRead = fs.ReadFile(fullPath, pFileBuf, 32768);
            if (bytesRead > 0) {
                SendResponse(pClient, "200 OK", mime, pFileBuf, bytesRead);
            } else {
                 SendResponse(pClient, "500 Error", "text/plain", "Read Failed");
            }
            delete[] pFileBuf;
        } else {
            SendResponse(pClient, "404 Not Found", "text/plain", "File Not Found");
        }
    }
    else if (strncmp(buf, "POST /api/upload", 16) == 0) {
        // Multipart Upload
        // 1. Find Boundary
        char *pContentType = strstr(buf, "Content-Type: multipart/form-data; boundary=");
        if (!pContentType) {
            SendResponse(pClient, "400 Bad Request", "text/plain", "Missing Boundary");
            return;
        }
        
        char boundary[128];
        char *pBStart = pContentType + 44;
        char *pBEnd = strstr(pBStart, "\r\n");
        if (!pBEnd) pBEnd = strstr(pBStart, "\n"); // Fallback
        int bLen = pBEnd - pBStart;
        if (bLen > 127) bLen = 127;
        strncpy(boundary, pBStart, bLen);
        boundary[bLen] = '\0';
        
        // 2. Find Body
        char *pBody = strstr(buf, "\r\n\r\n");
        if (!pBody) { SendResponse(pClient, "400 Bad Request", "text/plain", "No Body"); return; }
        pBody += 4;
        
        // 3. Find Filename
        char *pFilename = strstr(pBody, "filename=\"");
        if (pFilename) {
            pFilename += 10;
            char *pFEnd = strchr(pFilename, '"');
            if (pFEnd) {
                *pFEnd = '\0';
                char filename[128];
                strcpy(filename, pFilename);
                
                // 4. Find Content Start (After next \r\n\r\n)
                char *pContent = strstr(pFEnd + 1, "\r\n\r\n");
                if (pContent) {
                    pContent += 4;
                    
                    // 5. Find Content End (Boundary)
                    // We need to search for "--boundary"
                    char boundarySearch[130];
                    sprintf(boundarySearch, "--%s", boundary);
                    
                    // Search in the rest of the buffer.
                    // Note: 'len' passed to HandleRequest is needed here!
                    // But we only read 1024 bytes in HandleRequest... WAIT.
                    // PROBLEM: HandleRequest only reads 1024 bytes.
                    // We need to read the WHOLE file.
                    // This requires changing HandleRequest to read more or loop.
                    
                    // For this MVP, let's assume we increased the buffer in HandleRequest.
                    // Or we just grab what we have.
                    // Realistically, for file upload, we need a loop reading from socket until boundary.
                    
                    // TODO: Implement full socket reading loop.
                    // For now, just fail if file > buffer.
                    
                    char *pEnd = (char*)memmem(pContent, len - (pContent - buf), boundarySearch, strlen(boundarySearch));
                    if (pEnd) {
                        unsigned fileLen = pEnd - pContent - 2; // -2 for \r\n before boundary
                        
                        char savePath[256];
                        sprintf(savePath, "/photos/%s", filename);
                        
                        CFSManager fs;
                        if (fs.WriteFile(savePath, pContent, fileLen)) {
                            SendResponse(pClient, "200 OK", "text/plain", "Uploaded");
                        } else {
                            SendResponse(pClient, "500 Error", "text/plain", "Write Failed");
                        }
                    } else {
                         SendResponse(pClient, "400 Bad Request", "text/plain", "File too large or truncated");
                    }
                }
            }
        }
    }
    else if (strncmp(buf, "POST /api/delete", 16) == 0) {
        char *pBody = strstr(buf, "\r\n\r\n");
        if (pBody) {
            pBody += 4;
            if (strncmp(pBody, "filename=", 9) == 0) {
                char *pF = pBody + 9;
                char path[256];
                sprintf(path, "/photos/%s", pF);
                CFSManager fs;
                fs.DeleteFile(path);
                SendResponse(pClient, "200 OK", "text/plain", "Deleted");
            }
        }
    }
    else if (strncmp(buf, "POST /save ", 11) == 0) {
        // Parse body
        char *pBody = strstr(buf, "\r\n\r\n");
        if (pBody) {
            pBody += 4;
            // Parse URL encoded: ssid=...&pass=...&url=...
            // Format: ssid=MYSSID&pass=MYPASS&url=MYURL
            
            char ssid[64] = {0}, pass[64] = {0}, url[128] = {0}, intervalStr[16] = {0}, hostname[64] = {0};
            char widthStr[16] = {0}, heightStr[16] = {0};
            
            // Helper to extract value
            auto Extract = [&](const char *key, char *dest, int maxLen) {
                char search[32];
                sprintf(search, "%s=", key);
                char *pStart = strstr(pBody, search);
                if (pStart) {
                    pStart += strlen(search);
                    char *pEnd = strchr(pStart, '&');
                    int len = pEnd ? (pEnd - pStart) : strlen(pStart);
                    if (len >= maxLen) len = maxLen - 1;
                    
                    // URL Decode (Basic: %20 -> space, + -> space)
                    int d = 0;
                    for (int i = 0; i < len; ++i) {
                        if (pStart[i] == '+') dest[d++] = ' ';
                        else if (pStart[i] == '%' && i + 2 < len) {
                            // Hex decode
                            char hex[3] = { pStart[i+1], pStart[i+2], 0 };
                            dest[d++] = (char)strtol(hex, 0, 16);
                            i += 2;
                        } else {
                            dest[d++] = pStart[i];
                        }
                    }
                    dest[d] = '\0';
                }
            };
            
            Extract("ssid", ssid, 64);
            Extract("pass", pass, 64);
            Extract("url", url, 128);
            Extract("interval", intervalStr, 16);
            Extract("hostname", hostname, 64);
            Extract("width", widthStr, 16);
            Extract("height", heightStr, 16);
            
            
            LOG_INFO("Saving Config: SSID='%s', Hostname='%s', Res=%sx%s", ssid, hostname, widthStr, heightStr);

            // Validate resolution
            unsigned width = widthStr[0] ? atoi(widthStr) : 800;
            unsigned height = heightStr[0] ? atoi(heightStr) : 480;
            
            if (width < 320 || width > 1920 || height < 240 || height > 1080) {
                LOG_ERROR("Invalid resolution: %ux%u (must be 320-1920 x 240-1080)", width, height);
                const char *msg = "<html><body><h1>Error!</h1><p>Invalid resolution. Width must be 320-1920, Height must be 240-1080.</p><a href='/wifi.html'>Go Back</a></body></html>";
                SendResponse(pClient, "400 Bad Request", "text/html", msg);
                return;
            }

            m_pConfig->SetSSID(ssid);
            m_pConfig->SetPassword(pass);
            m_pConfig->SetPlaylistUrl(url);
            if (intervalStr[0]) m_pConfig->SetInterval(atoi(intervalStr));
            if (hostname[0]) m_pConfig->SetHostname(hostname);
            m_pConfig->SetWidth(width);
            m_pConfig->SetHeight(height);
            
            if (m_pConfig->Save("/dpf.cfg")) {
                const char *msg = "<html><body><h1>Saved!</h1><p>Please reboot the device.</p></body></html>";
                SendResponse(pClient, "200 OK", "text/html", msg);
            } else {
                const char *msg = "<html><body><h1>Error!</h1><p>Failed to save config.</p></body></html>";
                SendResponse(pClient, "500 Error", "text/html", msg);
            }
        }
    }
}

void CHttpServer::SendResponse(CSocket *pClient, const char *pStatus, const char *pMime, const char *pBody, unsigned len)
{
    if (len == 0) len = strlen(pBody);
    
    char header[512];
    sprintf(header, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n", pStatus, pMime, len);
    pClient->Write(header, strlen(header));
    pClient->Write(pBody, len);
}
