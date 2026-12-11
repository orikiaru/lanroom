#include "probeudp.h"
#include "oi_socket.h"
#include "room_mgr.h"
#include "rpc_ids.h"

ProbeUdp::ProbeUdp()
{
}

const std::string ProbeUdp::GetIDString()
{
	return "ProbeUdp";
}

bool ProbeUdp::Source(sid_t iSessionId, uint32_t& iIp, uint16_t& iPort)
{
	::OI::Net::NetAddr stAddr;
	if (GetPeerAddr(iSessionId, stAddr) != OI_OK || stAddr.Family() != AF_INET)
	{
		return false;
	}
	const sockaddr_in* pAddr = (const sockaddr_in*)stAddr.NetAttrPtr();
	iIp = ntohl(pAddr->sin_addr.s_addr);
	iPort = stAddr.Port();
	return true;
}

::OI::Rpc::RpcTask ProbeUdp::HandleProbe(const ::OI::Rpc::RpcContext& stContext, const ::OI::RpcData::ProbeReq& stRequest)
{
	uint32_t iSourceIp = 0;
	uint16_t iSourcePort = 0;
	if (!Source(stContext.iSessionId, iSourceIp, iSourcePort))
	{
		co_return OI_ERR_NOT_FOUND;
	}
	co_return RoomMgr::GetInstance().Probe(stRequest, iSourceIp, iSourcePort);
}

int32_t ProbeUdp::Init()
{
	return ::OI::Rpc::ProtoSessionManager::Init();
}

void ProbeUdp::OnAddSession(::OI::Net::Session* pSession)
{
	(void)pSession;
}

void ProbeUdp::OnDelSession(const ::OI::Net::Session* pSession)
{
	(void)pSession;
}
