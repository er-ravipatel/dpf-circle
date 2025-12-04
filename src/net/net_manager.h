#ifndef _NET_MANAGER_H_
#define _NET_MANAGER_H_

#include <circle/net/netsubsystem.h>

class CNetManager {
public:
    CNetManager(CNetSubSystem *pNet);
    
    bool Initialize();
    void Update();

private:
    CNetSubSystem *m_pNet;
};

#endif
