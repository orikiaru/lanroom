#include "roomclient.h"
#include "room_mgr.h"
#include "rpc_ids.h"

RoomClient::RoomClient()
{
}

RoomClient::~RoomClient()
{
}

const std::string RoomClient::GetIDString()
{
	return "RoomClient";
}

::OI::Rpc::RpcTask RoomClient::HandleRoomCast(const ::OI::Rpc::RpcContext& stContext, const ::OI::RpcData::RoomCastReq& stRequest)
{
	(void)stContext;
	RoomMgr::GetInstance().ApplyCast(stRequest);
	co_return OI_OK;
}

::OI::Rpc::RpcTask RoomClient::HandleCarry(const ::OI::Rpc::RpcContext& stContext, const ::OI::RpcData::CarryReq& stRequest)
{
	(void)stContext;
	co_return RoomMgr::GetInstance().Carried(stRequest);
}

int32_t RoomClient::Init()
{
	int32_t iCode = ::OI::Rpc::ProtoMultiClientManager::Init();
	if (iCode != OI_OK)
	{
		return iCode;
	}
	return UseHost(m_sHost);
}

void RoomClient::SetHost(const std::string& sHost)
{
	m_sHost = sHost;
}

int32_t RoomClient::UseHost(const std::string& sHost)
{
	if (sHost.empty())
	{
		return OI_OK;
	}
	return UseAddress(sHost, GetStrPort());
}
