#ifndef _HTTP_CLIENT_H_
#define _HTTP_CLIENT_H_

#include <circle/net/socket.h>
#include <circle/net/ipaddress.h>
#include <circle/addon/net/dnsclient.h>

class CHttpClient {
public:
    CHttpClient();
    
    // Download a file from URL to local path
    // Returns true on success
    bool DownloadFile(const char *pUrl, const char *pLocalPath);

private:
    // Helper to parse URL
    bool ParseUrl(const char *pUrl, char *pHost, u16 *pPort, char *pPath);
};

#endif
