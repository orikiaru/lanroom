#pragma once
#include "oi_coro.h"
#include "oi_lock.h"
#include "oi_rpcdata_clientview.h"
#include "oi_singleton.h"
#include <string>
#include <time.h>

// 拉起一份改名为 lanroom-core.exe 的 Mihomo。它自己建 TUN，把本机流量转到已经在听的 HTTP 代理。
// TUN 只接管假地址段，上游代理自己的出站走真实地址，不会被抓回 TUN。
class ProxyForward
{
	DECLARE_SINGLETON(ProxyForward)
	ProxyForward();

	void SetStatus(const std::string& sStatus);

	void RememberSockets(int32_t iEstablished, int32_t iFinWait, int32_t iTimeWait, int32_t iTotal, int32_t iChecked, const std::string& sSocketResult);

	// 只结束进程、不等它退出，给更新协程用。
	void Abort(const std::string& sStatus);

	mutable ::OI::Thread::Mutex m_stMutex;
	std::string m_sStatus = "未启动";
	void* m_pProcess = nullptr;
	void* m_pJob = nullptr;
	std::string m_sHost;
	int32_t m_iPort = 0;
	time_t m_iNextCheck = 0;
	int32_t m_iEstablished = 0;
	int32_t m_iFinWait = 0;
	int32_t m_iTimeWait = 0;
	int32_t m_iSocketTotal = 0;
	int32_t m_iSocketChecked = 0;
	std::string m_sSocketResult;

  public:
	bool Start(const std::string& sProxy);
	void Stop();
	std::string Status() const;
	void CountSockets(const std::string& sHost, int iPort);
	void WriteSockets(::OI::RpcData::ClientView& stView) const;
	// 转发在跑时每 5 秒数一次连上游的套接字，堆积过多就判回环并停掉。
	::OI::Coro::Task OnSecondUpdate(time_t iNow);
};
