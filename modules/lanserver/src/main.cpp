#include "probeudp.h"
#include "oi_app.h"
#include "oi_base.h"
#include "oi_config.h"
#include "oi_log.h"
#include "oi_module_components.h"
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
		if ((iStatus = ModuleComponents::Start()) != OI_OK)
		{
			return iStatus;
		}
		std::string sIp;
		::OI::Base::Config::GlobalConfig().GetAs("ProbeUdp.ip", sIp);
		printf("lanroom server listen %s:%u\n", sIp.c_str(), ProbeUdp::GetInstance().LocalPort());
		fflush(stdout);
		return OI_OK;
	});
}
