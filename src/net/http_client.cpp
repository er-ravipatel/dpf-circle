#include "http_client.h"
#include "../platform/logger.h"
#include "../fs/fs_manager.h"
#include <circle/util.h>
#include <circle/net/netsubsystem.h>

CHttpClient::CHttpClient()
{
}

bool CHttpClient::ParseUrl(const char *pUrl, char *pHost, u16 *pPort, char *pPath)
{
    // Very basic parser: http://host:port/path
    if (strncmp(pUrl, "http://", 7) != 0) return false;
    
    const char *pStart = pUrl + 7;
    const char *pSlash = strchr(pStart, '/');
    const char *pColon = strchr(pStart, ':');
    
    if (!pSlash) {
        strcpy(pHost, pStart);
        strcpy(pPath, "/");
        *pPort = 80;
    } else {
        unsigned hostLen = pSlash - pStart;
        if (pColon && pColon < pSlash) {
            hostLen = pColon - pStart;
            *pPort = atoi(pColon + 1);
        } else {
            *pPort = 80;
        }
        strncpy(pHost, pStart, hostLen);
        pHost[hostLen] = '\0';
        strcpy(pPath, pSlash);
    }
    return true;
}

bool CHttpClient::DownloadFile(const char *pUrl, const char *pLocalPath)
{
    char host[128];
    u16 port;
    char path[256];
    
    if (!ParseUrl(pUrl, host, &port, path)) {
        LOG_ERROR("Invalid URL: %s", pUrl);
        return false;
    }

    LOG_INFO("Downloading %s from %s:%u...", path, host, port);

    // Resolve DNS
    CIPAddress ip;
    if (CIPAddress::TryParse(host, ip)) {
        // It was already an IP string
    } else {
        // Need to resolve
        // We assume CDNSClient is available. 
        // Note: CDNSClient usually requires the scheduler to be running and might block or use a callback.
        // For a simple blocking implementation in a dedicated task or main loop:
        
        // Since we are in a bare metal environment, we might not have a full resolver ready without setup.
        // However, Circle's CNetSubSystem usually has a resolver or we use CDNSClient.
        // Let's instantiate a temporary DNS client.
        
        CDNSClient DNSClient(GetNetSystem());
        if (!DNSClient.GetHostByName(host, ip)) {
            LOG_ERROR("DNS resolution failed for %s", host);
            return false;
        }
    }
    
    CSocket socket(GetNetSystem());
    if (socket.Connect(ip, port) < 0) {
        LOG_ERROR("Connect failed");
        return false;
    }

    // Send GET request
    char req[512];
    snprintf(req, sizeof(req), "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n", path, host);
    socket.Write(req, strlen(req));

    // Read response
    // Skip headers
    // Write body to file
    
    CFSManager fs;
    // Open file for write...
    
    // ... Implementation of reading loop ...
    
    socket.Close();
    return true;
}
