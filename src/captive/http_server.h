#ifndef _HTTP_SERVER_H_
#define _HTTP_SERVER_H_

#include <circle/net/socket.h>
#include "../config/config_manager.h"

class CHttpServer {
public:
    CHttpServer(CConfigManager *pConfig);
#ifndef _HTTP_SERVER_H_
#define _HTTP_SERVER_H_

#include <circle/net/socket.h>
#include "../config/config_manager.h"

class CHttpServer {
public:
    CHttpServer(CConfigManager *pConfig);
    
    bool Initialize();
    void Process(); // Call periodically to handle requests

private:
    void HandleRequest(CSocket *pClient);
    void SendResponse(CSocket *pClient, const char *pStatus, const char *pMime, const char *pBody, unsigned len = 0);

private:
    CConfigManager *m_pConfig;
    CSocket *m_pListeningSocket;
};

#endif
