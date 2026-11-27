#include "roomserver.h"
#include "roomudp.h"
#include "oi_app.h"
#include "oi_base.h"
#include "oi_config.h"
#include "oi_log.h"
#include "oi_redis.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>

int main(int iArgumentCount, char* vArguments[])
{
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);
	const char* pConfig = nullptr;
	int32_t iCode = ::OI::Base::ParseConfigArgument(iArgumentCount, vArguments, pConfig);
	if (iCode != OI_OK)
	{
		return iCode;
	}
	if (!pConfig)
	{
		pConfig = iArgumentCount > 1 && vArguments[1][0] ? vArguments[1] : "config/server.toml";
	}
	iCode = ::OI::Base::StartFramework(pConfig);
	if (iCode != OI_OK)
	{
		return iCode;
	}
	return ::OI::Base::RunFramework([]() -> int32_t
	{
		if (::OI::Log::Init() != OI_OK)
		{
			::OI::Log::InitLocal(NULL);
		}
		int32_t iStatus = ::OI::Redis::RedisClient::GetInstance().Init();
		if (iStatus != OI_OK)
		{
			fprintf(stderr, "redis client init failed code=%d\n", iStatus);
			return iStatus;
		}
		::OI::Redis::RedisClient::GetInstance().StartClient();
		if ((iStatus = RoomServer::GetInstance().Init()) != OI_OK || (iStatus = RoomServer::GetInstance().StartServer()) != OI_OK)
		{
			fprintf(stderr, "room rpc listen failed code=%d\n", iStatus);
			return iStatus;
		}
		if ((iStatus = RoomUdp::GetInstance().Init()) != OI_OK || (iStatus = RoomUdp::GetInstance().StartServer()) != OI_OK)
		{
			fprintf(stderr, "udp bind failed code=%d\n", iStatus);
			return iStatus;
		}
		std::string sIp;
		::OI::Base::Config::GlobalConfig().GetAs("RoomUdp.ip", sIp);
		printf("lanroom server listen %s:%u\n", sIp.c_str(), RoomUdp::GetInstance().LocalPort());
		fflush(stdout);
		return OI_OK;
	});
}
