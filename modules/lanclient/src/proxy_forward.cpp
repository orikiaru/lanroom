#include "proxy_forward.h"
#include "oi_lock.h"
#include "oi_log.h"

namespace
{
// 连上游的 FIN_WAIT + TIME_WAIT 超过这个数就判回环。正常浏览只有几十到几百。
const int32_t kLoopSockets = 3000;
const time_t kCheckSeconds = 5;
}

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <vector>
#endif

ProxyForward::ProxyForward()
{
}

void ProxyForward::SetStatus(const std::string& sStatus)
{
	::OI::Thread::MutexGuard stLock(m_stMutex);
	m_sStatus = sStatus;
}

#ifdef _WIN32
namespace
{
bool ParseProxy(const std::string& sProxy, std::string& sHost, int& iPort)
{
	std::string sText = sProxy.empty() ? "127.0.0.1:7890" : sProxy;
	size_t iColon = sText.rfind(':');
	if (iColon == std::string::npos || iColon == 0 || iColon + 1 >= sText.size())
	{
		return false;
	}
	sHost = sText.substr(0, iColon);
	std::string sPort = sText.substr(iColon + 1);
	if (sHost.empty() || sPort.empty())
	{
		return false;
	}
	for (unsigned char iChar : sHost)
	{
		bool bOk = (iChar >= '0' && iChar <= '9') || (iChar >= 'a' && iChar <= 'z') || (iChar >= 'A' && iChar <= 'Z') || iChar == '.' || iChar == '-' || iChar == '_';
		if (!bOk)
		{
			return false;
		}
	}
	for (unsigned char iChar : sPort)
	{
		if (iChar < '0' || iChar > '9')
		{
			return false;
		}
	}
	iPort = atoi(sPort.c_str());
	return iPort > 0 && iPort <= 65535;
}

std::string ProbeError(int iError)
{
	if (iError == WSAEADDRINUSE || iError == WSAENOBUFS)
	{
		return "本机端口用光了，等两分钟 TIME_WAIT 消掉再试";
	}
	if (iError == WSAECONNREFUSED)
	{
		return "没有在听";
	}
	return "连不上 code=" + std::to_string(iError);
}

// 空串表示能连上。
std::string ProbeTcp(const std::string& sHost, int iPort)
{
	WSADATA stWsa = {};
	if (WSAStartup(MAKEWORD(2, 2), &stWsa) != 0)
	{
		return "";
	}
	addrinfo stHint = {};
	stHint.ai_family = AF_INET;
	stHint.ai_socktype = SOCK_STREAM;
	addrinfo* pInfo = NULL;
	std::string sPort = std::to_string(iPort);
	if (getaddrinfo(sHost.c_str(), sPort.c_str(), &stHint, &pInfo) != 0 || pInfo == NULL)
	{
		WSACleanup();
		return "地址解析不了";
	}
	SOCKET pSock = socket(pInfo->ai_family, pInfo->ai_socktype, pInfo->ai_protocol);
	if (pSock == INVALID_SOCKET)
	{
		std::string sReason = ProbeError(WSAGetLastError());
		freeaddrinfo(pInfo);
		WSACleanup();
		return sReason;
	}
	u_long iMode = 1;
	ioctlsocket(pSock, FIONBIO, &iMode);
	int iConnect = connect(pSock, pInfo->ai_addr, (int)pInfo->ai_addrlen);
	freeaddrinfo(pInfo);
	if (iConnect == 0)
	{
		closesocket(pSock);
		WSACleanup();
		return "";
	}
	int iConnectError = WSAGetLastError();
	if (iConnectError != WSAEWOULDBLOCK)
	{
		closesocket(pSock);
		WSACleanup();
		return ProbeError(iConnectError);
	}
	fd_set stWrite;
	FD_ZERO(&stWrite);
	FD_SET(pSock, &stWrite);
	fd_set stFail;
	FD_ZERO(&stFail);
	FD_SET(pSock, &stFail);
	timeval stWait = {};
	stWait.tv_usec = 400000;
	int iReady = select(0, NULL, &stWrite, &stFail, &stWait);
	int iError = 0;
	int iLen = sizeof(iError);
	getsockopt(pSock, SOL_SOCKET, SO_ERROR, (char*)&iError, &iLen);
	closesocket(pSock);
	WSACleanup();
	if (iReady <= 0)
	{
		return "连接超时";
	}
	return iError == 0 ? std::string() : ProbeError(iError);
}

std::wstring ExeDirectory()
{
	wchar_t vPath[MAX_PATH];
	DWORD iCount = GetModuleFileNameW(NULL, vPath, MAX_PATH);
	if (iCount == 0 || iCount >= MAX_PATH)
	{
		return L".";
	}
	std::wstring sPath(vPath, vPath + iCount);
	size_t iSlash = sPath.find_last_of(L"\\/");
	if (iSlash == std::wstring::npos)
	{
		return L".";
	}
	return sPath.substr(0, iSlash);
}

bool FileExists(const std::wstring& sPath)
{
	DWORD iAttr = GetFileAttributesW(sPath.c_str());
	return iAttr != INVALID_FILE_ATTRIBUTES && (iAttr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

std::wstring FindCore(const std::wstring& sExeDir)
{
	wchar_t vEnv[32768];
	DWORD iEnv = GetEnvironmentVariableW(L"LANROOM_MIHOMO", vEnv, 32768);
	if (iEnv > 0 && iEnv < 32768 && FileExists(vEnv))
	{
		return vEnv;
	}
	const wchar_t* vNames[] = {L"\\mihomo.exe", L"\\ApexCore.exe"};
	for (const wchar_t* pName : vNames)
	{
		std::wstring sPath = sExeDir + pName;
		if (FileExists(sPath))
		{
			return sPath;
		}
	}
	const wchar_t* pApex = L"C:\\Program Files (x86)\\肥猫云-官方版\\ApexCore.exe";
	if (FileExists(pApex))
	{
		return pApex;
	}
	return L"";
}

bool SameSize(const std::wstring& sSource, const std::wstring& sDest)
{
	WIN32_FILE_ATTRIBUTE_DATA stSource = {};
	WIN32_FILE_ATTRIBUTE_DATA stDest = {};
	if (!GetFileAttributesExW(sSource.c_str(), GetFileExInfoStandard, &stSource) || !GetFileAttributesExW(sDest.c_str(), GetFileExInfoStandard, &stDest))
	{
		return false;
	}
	return stSource.nFileSizeLow == stDest.nFileSizeLow && stSource.nFileSizeHigh == stDest.nFileSizeHigh;
}

bool CopyIfDifferent(const std::wstring& sSource, const std::wstring& sDest)
{
	if (!FileExists(sSource))
	{
		return false;
	}
	if (_wcsicmp(sSource.c_str(), sDest.c_str()) == 0)
	{
		return true;
	}
	if (SameSize(sSource, sDest))
	{
		return true;
	}
	return CopyFileW(sSource.c_str(), sDest.c_str(), FALSE) == TRUE;
}

bool WriteText(const std::wstring& sPath, const std::string& sText)
{
	HANDLE pFile = CreateFileW(sPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (pFile == INVALID_HANDLE_VALUE)
	{
		return false;
	}
	DWORD iWritten = 0;
	BOOL bOk = WriteFile(pFile, sText.data(), (DWORD)sText.size(), &iWritten, NULL);
	CloseHandle(pFile);
	return bOk == TRUE && iWritten == sText.size();
}

// 虚拟网卡只接管假地址段。应用经这里的 DNS 拿到假地址，连接按域名交给上游；
// 上游自己解析出的真实地址不在接管范围，它的出站不会再被抓回来。
std::string BuildConfig(const std::string& sHost, int iPort)
{
	return
	    "mode: rule\n"
	    "log-level: warning\n"
	    "ipv6: false\n"
	    "find-process-mode: off\n"
	    "tun:\n"
	    "  enable: true\n"
	    "  device: lanroom-proxy\n"
	    "  stack: gvisor\n"
	    "  auto-route: true\n"
	    "  auto-detect-interface: false\n"
	    "  strict-route: false\n"
	    "  route-address:\n"
	    "    - 198.18.0.0/16\n"
	    "  dns-hijack:\n"
	    "    - any:53\n"
	    "dns:\n"
	    "  enable: true\n"
	    "  ipv6: false\n"
	    "  listen: 127.0.0.1:1054\n"
	    "  enhanced-mode: fake-ip\n"
	    "  fake-ip-range: 198.18.0.1/16\n"
	    "  fake-ip-filter:\n"
	    "    - '+.lan'\n"
	    "    - '+.local'\n"
	    "    - '+.msftconnecttest.com'\n"
	    "    - '+.msftncsi.com'\n"
	    "    - 'time.*.com'\n"
	    "    - 'ntp.*.com'\n"
	    "    - '+.stun.*.*'\n"
	    "  default-nameserver:\n"
	    "    - 223.5.5.5\n"
	    "  nameserver:\n"
	    "    - 223.5.5.5\n"
	    "proxies:\n"
	    "  - name: upstream\n"
	    "    type: http\n"
	    "    server: " +
	    sHost + "\n    port: " + std::to_string(iPort) + "\n"
	    "rules:\n"
	    "  - MATCH,upstream\n";
}

std::wstring EnvironmentWithPath(const std::wstring& sPrefix)
{
	wchar_t* pBlock = GetEnvironmentStringsW();
	if (pBlock == NULL)
	{
		return std::wstring();
	}
	std::wstring sOut;
	bool bPatched = false;
	for (wchar_t* pCursor = pBlock; *pCursor != 0;)
	{
		std::wstring sItem = pCursor;
		pCursor += sItem.size() + 1;
		size_t iEq = sItem.find(L'=');
		if (!bPatched && iEq == 4 && _wcsnicmp(sItem.c_str(), L"PATH", 4) == 0)
		{
			sItem = sItem.substr(0, iEq + 1) + sPrefix + L";" + sItem.substr(iEq + 1);
			bPatched = true;
		}
		sOut += sItem;
		sOut.push_back(L'\0');
	}
	if (!bPatched)
	{
		sOut += L"PATH=" + sPrefix;
		sOut.push_back(L'\0');
	}
	sOut.push_back(L'\0');
	FreeEnvironmentStringsW(pBlock);
	return sOut;
}

std::string LogTail(const std::wstring& sPath)
{
	HANDLE pFile = CreateFileW(sPath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (pFile == INVALID_HANDLE_VALUE)
	{
		return "";
	}
	LARGE_INTEGER stSize = {};
	if (!GetFileSizeEx(pFile, &stSize) || stSize.QuadPart <= 0)
	{
		CloseHandle(pFile);
		return "";
	}
	int iRead = 800;
	if (stSize.QuadPart < iRead)
	{
		iRead = (int)stSize.QuadPart;
	}
	LARGE_INTEGER stMove = {};
	stMove.QuadPart = -iRead;
	SetFilePointerEx(pFile, stMove, NULL, FILE_END);
	std::string sText((size_t)iRead, '\0');
	DWORD iGot = 0;
	ReadFile(pFile, sText.data(), (DWORD)iRead, &iGot, NULL);
	CloseHandle(pFile);
	sText.resize(iGot);
	while (!sText.empty() && (sText.back() == '\n' || sText.back() == '\r'))
	{
		sText.pop_back();
	}
	size_t iCut = sText.find_last_of("\r\n");
	if (iCut != std::string::npos)
	{
		sText.erase(0, iCut + 1);
	}
	for (char& iChar : sText)
	{
		if (iChar == '\t')
		{
			iChar = ' ';
		}
	}
	if (sText.size() > 180)
	{
		sText.erase(0, sText.size() - 180);
	}
	return sText;
}

bool Launch(const std::wstring& sCore, const std::wstring& sDir, const std::wstring& sLog, HANDLE& pProcess, HANDLE& pJob, std::string& sError)
{
	pProcess = NULL;
	pJob = NULL;
	std::wstring sCmd = L"\"" + sCore + L"\" -d \"" + sDir + L"\" -f \"" + sDir + L"\\config.yaml\"";
	std::vector<wchar_t> vCmd(sCmd.begin(), sCmd.end());
	vCmd.push_back(L'\0');
	SECURITY_ATTRIBUTES stSa = {};
	stSa.nLength = sizeof(stSa);
	stSa.bInheritHandle = TRUE;
	HANDLE pLog = CreateFileW(sLog.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &stSa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	HANDLE pNul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &stSa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (pLog == INVALID_HANDLE_VALUE || pNul == INVALID_HANDLE_VALUE)
	{
		if (pLog != INVALID_HANDLE_VALUE)
		{
			CloseHandle(pLog);
		}
		if (pNul != INVALID_HANDLE_VALUE)
		{
			CloseHandle(pNul);
		}
		sError = "打不开转发日志";
		return false;
	}
	STARTUPINFOW stSi = {};
	stSi.cb = sizeof(stSi);
	stSi.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	stSi.wShowWindow = SW_HIDE;
	stSi.hStdInput = pNul;
	stSi.hStdOutput = pLog;
	stSi.hStdError = pLog;
	std::wstring sEnv = EnvironmentWithPath(sDir);
	PROCESS_INFORMATION stPi = {};
	BOOL bOk = CreateProcessW(sCore.c_str(), vCmd.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT, sEnv.empty() ? NULL : (LPVOID)sEnv.data(), sDir.c_str(), &stSi, &stPi);
	CloseHandle(pLog);
	CloseHandle(pNul);
	if (!bOk)
	{
		sError = "启动转发失败 code=" + std::to_string(GetLastError());
		return false;
	}
	HANDLE pCreated = CreateJobObjectW(NULL, NULL);
	if (pCreated != NULL)
	{
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION stLimit = {};
		stLimit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
		if (!SetInformationJobObject(pCreated, JobObjectExtendedLimitInformation, &stLimit, sizeof(stLimit)) || !AssignProcessToJobObject(pCreated, stPi.hProcess))
		{
			CloseHandle(pCreated);
			pCreated = NULL;
		}
	}
	ResumeThread(stPi.hThread);
	CloseHandle(stPi.hThread);
	pProcess = stPi.hProcess;
	pJob = pCreated;
	return true;
}
}

bool ProxyForward::Start(const std::string& sProxy)
{
	Stop();
	std::string sHost;
	int iPort = 0;
	if (!ParseProxy(sProxy, sHost, iPort))
	{
		SetStatus("代理地址不对");
		return false;
	}
	std::string sProbe = ProbeTcp(sHost, iPort);
	if (!sProbe.empty())
	{
		SetStatus(sHost + ":" + std::to_string(iPort) + " " + sProbe);
		return false;
	}
	CountSockets(sHost, iPort);
	int32_t iPile = 0;
	{
		::OI::Thread::MutexGuard stLock(m_stMutex);
		iPile = m_iFinWait + m_iTimeWait;
	}
	if (iPile > kLoopSockets)
	{
		SetStatus("连 " + sHost + ":" + std::to_string(iPort) + " 的旧套接字还有 " + std::to_string(iPile) + " 个，等两分钟再试");
		return false;
	}
	std::wstring sExeDir = ExeDirectory();
	std::wstring sSource = FindCore(sExeDir);
	if (sSource.empty())
	{
		SetStatus("找不到 Mihomo");
		return false;
	}
	std::wstring sDir = sExeDir + L"\\proxy-forward";
	if (!CreateDirectoryW(sDir.c_str(), NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
	{
		SetStatus("建不了转发目录");
		return false;
	}
	std::wstring sCore = sDir + L"\\lanroom-core.exe";
	if (!CopyIfDifferent(sSource, sCore))
	{
		SetStatus("复制转发程序失败");
		return false;
	}
	CopyIfDifferent(sExeDir + L"\\wintun.dll", sDir + L"\\wintun.dll");
	if (!WriteText(sDir + L"\\config.yaml", BuildConfig(sHost, iPort)))
	{
		SetStatus("写转发配置失败");
		return false;
	}
	HANDLE pProcess = NULL;
	HANDLE pJob = NULL;
	std::wstring sLog = sDir + L"\\core.log";
	std::string sError;
	if (!Launch(sCore, sDir, sLog, pProcess, pJob, sError))
	{
		SetStatus(sError.empty() ? std::string("启动转发失败") : sError);
		return false;
	}
	if (WaitForSingleObject(pProcess, 1500) != WAIT_TIMEOUT)
	{
		std::string sTail = LogTail(sLog);
		CloseHandle(pProcess);
		if (pJob != NULL)
		{
			CloseHandle(pJob);
		}
		SetStatus(sTail.empty() ? std::string("转发进程马上退出了") : sTail);
		return false;
	}
	::OI::Thread::MutexGuard stLock(m_stMutex);
	m_pProcess = pProcess;
	m_pJob = pJob;
	m_sHost = sHost;
	m_iPort = iPort;
	m_iNextCheck = 0;
	m_sStatus = "转发到 " + sHost + ":" + std::to_string(iPort);
	return true;
}

void ProxyForward::Abort(const std::string& sStatus)
{
	HANDLE pProcess = NULL;
	HANDLE pJob = NULL;
	{
		::OI::Thread::MutexGuard stLock(m_stMutex);
		pProcess = (HANDLE)m_pProcess;
		pJob = (HANDLE)m_pJob;
		m_pProcess = nullptr;
		m_pJob = nullptr;
		m_sStatus = sStatus;
	}
	if (pProcess != NULL)
	{
		TerminateProcess(pProcess, 0);
		CloseHandle(pProcess);
	}
	if (pJob != NULL)
	{
		CloseHandle(pJob);
	}
}

::OI::Coro::Task ProxyForward::OnSecondUpdate(time_t iNow)
{
	std::string sHost;
	int32_t iPort = 0;
	{
		::OI::Thread::MutexGuard stLock(m_stMutex);
		if (m_pProcess == nullptr || iNow < m_iNextCheck)
		{
			co_return;
		}
		m_iNextCheck = iNow + kCheckSeconds;
		sHost = m_sHost;
		iPort = m_iPort;
	}
	CountSockets(sHost, iPort);
	int32_t iPile = 0;
	{
		::OI::Thread::MutexGuard stLock(m_stMutex);
		iPile = m_iFinWait + m_iTimeWait;
	}
	if (iPile > kLoopSockets)
	{
		LOG_WARNING("ProxyForward::OnSecondUpdate loop upstream=%s:%d pile=%d", sHost.c_str(), iPort, iPile);
		Abort("连 " + sHost + ":" + std::to_string(iPort) + " 的套接字堆到 " + std::to_string(iPile) + " 个，疑似回环，已自动停止");
	}
	co_return;
}

void ProxyForward::Stop()
{
	HANDLE pProcess = NULL;
	HANDLE pJob = NULL;
	{
		::OI::Thread::MutexGuard stLock(m_stMutex);
		pProcess = (HANDLE)m_pProcess;
		pJob = (HANDLE)m_pJob;
		m_pProcess = nullptr;
		m_pJob = nullptr;
	}
	if (pProcess != NULL)
	{
		TerminateProcess(pProcess, 0);
		WaitForSingleObject(pProcess, 3000);
		CloseHandle(pProcess);
	}
	if (pJob != NULL)
	{
		CloseHandle(pJob);
	}
	SetStatus("已停止");
}

void ProxyForward::CountSockets(const std::string& sHost, int iPort)
{
	if (iPort <= 0 || iPort > 65535)
	{
		RememberSockets(0, 0, 0, 0, 0, "端口不对");
		return;
	}
	WSADATA stWsa = {};
	if (WSAStartup(MAKEWORD(2, 2), &stWsa) != 0)
	{
		RememberSockets(0, 0, 0, 0, 0, "读不到套接字表");
		return;
	}
	addrinfo stHint = {};
	stHint.ai_family = AF_INET;
	stHint.ai_socktype = SOCK_STREAM;
	addrinfo* pInfo = NULL;
	std::string sPort = std::to_string(iPort);
	if (getaddrinfo(sHost.c_str(), sPort.c_str(), &stHint, &pInfo) != 0 || pInfo == NULL)
	{
		WSACleanup();
		RememberSockets(0, 0, 0, 0, 0, "地址解析不了");
		return;
	}
	DWORD iRemoteAddr = ((sockaddr_in*)pInfo->ai_addr)->sin_addr.s_addr;
	freeaddrinfo(pInfo);
	std::vector<unsigned char> vBuf(sizeof(MIB_TCPTABLE));
	ULONG iSize = (ULONG)vBuf.size();
	DWORD iCode = GetExtendedTcpTable(vBuf.data(), &iSize, FALSE, AF_INET, TCP_TABLE_BASIC_ALL, 0);
	if (iCode == ERROR_INSUFFICIENT_BUFFER)
	{
		vBuf.resize(iSize);
		iCode = GetExtendedTcpTable(vBuf.data(), &iSize, FALSE, AF_INET, TCP_TABLE_BASIC_ALL, 0);
	}
	WSACleanup();
	if (iCode != NO_ERROR)
	{
		RememberSockets(0, 0, 0, 0, 0, "读不到套接字表");
		return;
	}
	auto* pTable = (MIB_TCPTABLE*)vBuf.data();
	int32_t iEstablished = 0;
	int32_t iFinWait = 0;
	int32_t iTimeWait = 0;
	int32_t iOther = 0;
	u_short iRemotePort = htons((u_short)iPort);
	for (DWORD iIndex = 0; iIndex < pTable->dwNumEntries; ++iIndex)
	{
		const MIB_TCPROW& stRow = pTable->table[iIndex];
		if (stRow.dwRemoteAddr != iRemoteAddr || stRow.dwRemotePort != iRemotePort)
		{
			continue;
		}
		if (stRow.dwState == MIB_TCP_STATE_ESTAB)
		{
			++iEstablished;
		}
		else if (stRow.dwState == MIB_TCP_STATE_FIN_WAIT1 || stRow.dwState == MIB_TCP_STATE_FIN_WAIT2)
		{
			++iFinWait;
		}
		else if (stRow.dwState == MIB_TCP_STATE_TIME_WAIT)
		{
			++iTimeWait;
		}
		else
		{
			++iOther;
		}
	}
	RememberSockets(iEstablished, iFinWait, iTimeWait, iEstablished + iFinWait + iTimeWait + iOther, 1, "");
}

std::string ProxyForward::Status() const
{
	::OI::Thread::MutexGuard stLock(m_stMutex);
	if (m_pProcess != nullptr)
	{
		DWORD iCode = 0;
		if (GetExitCodeProcess((HANDLE)m_pProcess, &iCode) && iCode != STILL_ACTIVE)
		{
			return "转发进程已退出";
		}
	}
	return m_sStatus;
}
#else
bool ProxyForward::Start(const std::string&)
{
	return false;
}

void ProxyForward::Stop()
{
}

std::string ProxyForward::Status() const
{
	return "";
}

void ProxyForward::CountSockets(const std::string&, int)
{
	RememberSockets(0, 0, 0, 0, 0, "仅 Windows 能检测套接字");
}

void ProxyForward::Abort(const std::string& sStatus)
{
	SetStatus(sStatus);
}

::OI::Coro::Task ProxyForward::OnSecondUpdate(time_t)
{
	co_return;
}
#endif

void ProxyForward::RememberSockets(int32_t iEstablished, int32_t iFinWait, int32_t iTimeWait, int32_t iTotal, int32_t iChecked, const std::string& sSocketResult)
{
	::OI::Thread::MutexGuard stLock(m_stMutex);
	m_iEstablished = iEstablished;
	m_iFinWait = iFinWait;
	m_iTimeWait = iTimeWait;
	m_iSocketTotal = iTotal;
	m_iSocketChecked = iChecked;
	m_sSocketResult = sSocketResult;
}

void ProxyForward::WriteSockets(::OI::RpcData::ClientView& stView) const
{
	::OI::Thread::MutexGuard stLock(m_stMutex);
	stView.iEstablished = m_iEstablished;
	stView.iFinWait = m_iFinWait;
	stView.iTimeWait = m_iTimeWait;
	stView.iSocketTotal = m_iSocketTotal;
	stView.iSocketChecked = m_iSocketChecked;
	stView.sSocketResult = m_sSocketResult;
}
