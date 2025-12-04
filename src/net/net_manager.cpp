#include "net_manager.h"
#include "../platform/logger.h"

CNetManager::CNetManager(CNetSubSystem *pNet)
    : m_pNet(pNet)
{
}

bool CNetManager::Initialize()
{
    // Net subsystem initialized by kernel
    return true;
}

void CNetManager::Update()
{
    // Poll network events if needed
}
