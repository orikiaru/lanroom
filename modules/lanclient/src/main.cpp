#include "client_gui.h"
#include "nic_mgr.h"
#include "room_mgr.h"
#include "roomclient.h"
#include "roomudp.h"
#include "oi_app.h"
#include "oi_base.h"
#include "oi_log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>

int main(int iArgumentCount, char* vArguments[])
{
	const char* pConfig = "config/client.toml";
	int32_t iCode = ::OI::Base::ParseConfigArgument(iArgumentCount, vArguments, pConfig);
	if (iCode != OI_OK)
	{
		return iCode;
	}
	std::string sServer = "120.48.43.244";
	std::string sRoom;
	std::string sMac;
	std::string sBind = "0.0.0.0";
	int iServerPort = 17000;
	int iNicPort = 0;
	std::string sProxy = "127.0.0.1:7890";
	bool bDrop = false;
	bool bTcp = false;
	for (int iIndex = 1; iIndex < iArgumentCount; ++iIndex)
	{
		std::string sArg = vArguments[iIndex];
		if (sArg == "--server" && iIndex + 1 < iArgumentCount)
		{
			sServer = vArguments[++iIndex];
		}
		else if (sArg == "--server-port" && iIndex + 1 < iArgumentCount)
		{
			iServerPort = atoi(vArguments[++iIndex]);
		}
		else if (sArg == "--room" && iIndex + 1 < iArgumentCount)
		{
			sRoom = vArguments[++iIndex];
		}
		else if (sArg == "--mac" && iIndex + 1 < iArgumentCount)
		{
			sMac = vArguments[++iIndex];
		}
		else if (sArg == "--bind" && iIndex + 1 < iArgumentCount)
		{
			sBind = vArguments[++iIndex];
		}
		else if (sArg == "--nic-port" && iIndex + 1 < iArgumentCount)
		{
			iNicPort = atoi(vArguments[++iIndex]);
		}
		else if (sArg == "--drop")
		{
			bDrop = true;
		}
		else if (sArg == "--tcp")
		{
			bTcp = true;
		}
		else if (sArg == "--proxy" && iIndex + 1 < iArgumentCount)
		{
			sProxy = vArguments[++iIndex];
		}
	}
	if (sRoom.empty())
	{
#if defined(_WIN32) || defined(__APPLE__)
		ClientGui stGui;
		return stGui.Run(pConfig, sServer, iServerPort, sBind, sProxy);
#else
		fprintf(stderr, "usage: lanroom-client --room name --mac aa:bb:cc:dd:ee:ff --nic-port N [--bind ip] [--server ip] [--server-port N]\n");
		return 2;
#endif
	}
	iCode = ::OI::Base::StartFramework(pConfig);
	if (iCode != OI_OK)
	{
		return iCode;
	}
	iCode = ::OI::Base::RunFramework([&sRoom, &sMac, &sServer, iServerPort, bDrop, bTcp, iNicPort, &sBind]() -> int32_t
	{
		if (::OI::Log::Init() != OI_OK)
		{
			::OI::Log::InitLocal(NULL);
		}
		if (!RoomMgr::GetInstance().Prepare(sRoom, sMac, sServer, (uint16_t)iServerPort, bDrop, bTcp) || !NicMgr::GetInstance().Listen((uint16_t)iNicPort))
		{
			fprintf(stderr, "usage: lanroom-client --room name --mac aa:bb:cc:dd:ee:ff --nic-port N [--bind ip] [--server ip] [--server-port N]\n");
			return 2;
		}
		int32_t iStatus = OI_OK;
		if ((iStatus = RoomUdp::GetInstance().Init(sBind)) != OI_OK || (iStatus = RoomUdp::GetInstance().StartServer()) != OI_OK)
		{
			fprintf(stderr, "udp bind failed code=%d\n", iStatus);
			return iStatus;
		}
		printf("lanroom client port %u\n", RoomUdp::GetInstance().LocalPort());
		fflush(stdout);
		if ((iStatus = RoomClient::GetInstance().Init()) != OI_OK)
		{
			fprintf(stderr, "RoomClient Init error code=%d\n", iStatus);
			return iStatus;
		}
		if ((iStatus = RoomClient::GetInstance().UseHost(sServer)) != OI_OK ||
		    (iStatus = RoomClient::GetInstance().Start()) != OI_OK)
		{
			fprintf(stderr, "RoomClient start failed code=%d\n", iStatus);
			return iStatus;
		}
		RoomMgr::GetInstance().Start();
		return OI_OK;
	});
	RoomMgr::GetInstance().Stop();
	return iCode;
}
