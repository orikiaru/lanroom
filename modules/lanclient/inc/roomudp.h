#pragma once
#include "lan_addr.h"
#include "oi_net.h"
#include "oi_rpc_coro.h"
#include "oi_rpcdata_framereq.h"
#include "oi_rpcdata_punchreq.h"
#include "oi_singleton.h"
#include <string>

class RoomUdp : public ::OI::Rpc::ProtoSessionManager
{
	DECLARE_SINGLETON(RoomUdp)
	RoomUdp();

	std::string m_sBind = "0.0.0.0";
	::OI::Rpc::RpcTask HandlePunch(const ::OI::Rpc::RpcContext& stContext, const ::OI::RpcData::PunchReq& stRequest);
	::OI::Rpc::RpcTask HandleFrame(const ::OI::Rpc::RpcContext& stContext, const ::OI::RpcData::FrameReq& stRequest);

  public:
	int32_t Init() override;
	void SetBind(const std::string& sBind);
	void RegisterProtocols();
	bool Source(sid_t iSessionId, uint32_t& iIp, uint16_t& iPort);
	sid_t Peer(uint32_t iIp, uint16_t iPort)
	{
		sid_t iSessionId = INVALID_SID;
		if (OpenPeer(::Lan::Ipv4::Text(iIp), std::to_string(iPort), iSessionId) != OI_OK)
		{
			return INVALID_SID;
		}
		return iSessionId;
	}
	const std::string GetIDString() override;

  private:
	// New protocol handler declarations are inserted here.
	void OnAddSession(::OI::Net::Session* pSession) override;
	void OnDelSession(const ::OI::Net::Session* pSession) override;
};
