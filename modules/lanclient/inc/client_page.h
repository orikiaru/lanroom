#pragma once
#include <string>

inline std::string QuoteJs(const std::string& sText)
{
	std::string sOut;
	sOut.push_back('"');
	for (unsigned char iChar : sText)
	{
		if (iChar == '\\' || iChar == '"')
		{
			sOut.push_back('\\');
		}
		sOut.push_back((char)iChar);
	}
	sOut.push_back('"');
	return sOut;
}

inline const char* ClientPageSource()
{
	return R"page(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<style>
  body { margin: 0; font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif; background: #eef1f4; color: #1c2430; }
  main { box-sizing: border-box; min-height: 100vh; padding: 28px 32px; }
  h1 { margin: 0 0 4px; font-size: 22px; font-weight: 650; }
  .sub { margin: 0 0 22px; color: #667085; font-size: 13px; }
  label { display: block; margin: 14px 0 6px; font-size: 13px; color: #475467; }
  input { width: 100%; box-sizing: border-box; height: 36px; border: 1px solid #d0d5dd; border-radius: 8px; padding: 0 12px; font: inherit; background: #fff; }
  input:focus { outline: 2px solid #b9d4ff; border-color: #3b82f6; }
  input:disabled { background: #f8fafc; color: #667085; }
  .check { display: flex; align-items: center; gap: 8px; margin-top: 14px; font-size: 13px; color: #475467; }
  .check input { width: auto; height: auto; }
  .split { display: flex; gap: 12px; }
  .split > div { flex: 1; }
  .bar { display: flex; align-items: center; justify-content: space-between; margin-top: 16px; }
  .mac { font-size: 13px; color: #667085; }
  button { height: 36px; padding: 0 18px; border: 0; border-radius: 8px; background: #175cd3; color: #fff; font: inherit; cursor: pointer; }
  button.leave { background: #b42318; }
  button:disabled { background: #98a2b3; cursor: default; }
  .tabs { display: flex; gap: 8px; margin: 0 0 18px; }
  .tab { height: 32px; padding: 0 14px; border: 1px solid #d0d5dd; border-radius: 999px; background: #fff; color: #344054; }
  .tab.on { background: #175cd3; color: #fff; border-color: #175cd3; }
  .page[hidden] { display: none; }
  .actions { display: flex; gap: 8px; margin-top: 16px; }
  button.ghost { background: #fff; color: #344054; border: 1px solid #d0d5dd; }
  .err { min-height: 20px; margin-top: 8px; color: #b42318; font-size: 13px; }
  section { margin-top: 22px; padding: 16px 18px; background: #fff; border: 1px solid #e4e7ec; border-radius: 12px; }
  .state { font-size: 18px; font-weight: 650; }
  .direct { color: #067647; }
  .relay { color: #b54708; }
  .wait { color: #175cd3; }
  .meta { margin-top: 10px; font-size: 13px; line-height: 1.8; color: #344054; white-space: pre-line; }
</style>
</head>
<body>
<main>
  <h1>lanroom</h1>
  <div class="tabs">
    <button type="button" class="tab on" data-tab="room">房间</button>
    <button type="button" class="tab" data-tab="proxy">本地代理转发</button>
  </div>
  <div class="page" id="page-room">
  <p class="sub">同一个房间里的两台机器，打通后直连，打不通就由服务器转发。</p>
  <label>房间</label>
  <input id="room" autocomplete="off">
  <div class="split">
    <div><label>服务器</label><input id="server" autocomplete="off"></div>
    <div><label>UDP 端口</label><input id="port" inputmode="numeric"></div>
  </div>
  <label class="check"><input id="tcp" type="checkbox">强制 TCP 转发</label>
  <div class="bar">
    <div class="mac" id="mac"></div>
    <button id="join">加入</button>
  </div>
  <div class="err" id="err"></div>
  <section>
    <div class="state" id="state">未加入</div>
    <div class="meta" id="meta"></div>
  </section>
  </div>
  <div class="page" id="page-proxy" hidden>
    <p class="sub">本机外网流量转到已经在听的 HTTP 代理。确定后才开始，取消就停。</p>
    <div class="split">
      <div><label>代理地址</label><input id="proxy-host" autocomplete="off"></div>
      <div><label>端口</label><input id="proxy-port" inputmode="numeric"></div>
    </div>
    <div class="actions">
      <button type="button" id="proxy-apply">确定</button>
      <button type="button" id="proxy-cancel" class="leave">取消</button>
      <button type="button" id="proxy-count" class="ghost">检测套接字</button>
    </div>
    <section>
      <label>结果</label>
      <div class="state" id="forward">未启动</div>
      <label>套接字</label>
      <div class="meta" id="socks">尚未检测</div>
    </section>
  </div>
</main>
<script>
const room = document.getElementById("room");
const server = document.getElementById("server");
const port = document.getElementById("port");
const join = document.getElementById("join");
const tcp = document.getElementById("tcp");
const state = document.getElementById("state");
server.value = __SERVER__;
port.value = __PORT__;
document.getElementById("mac").textContent = "本机 MAC  " + __MAC__;
function asObject(raw) {
  if (typeof raw === "string") {
    try { return JSON.parse(raw); } catch (e) { return {}; }
  }
  return raw || {};
}
function paint(v) {
  v = asObject(v);
  state.className = "state";
  state.textContent = v.sState || "未加入";
  if (v.sState === "直连") state.classList.add("direct");
  else if (v.sState === "服务器转发" || v.sState === "TCP 转发") state.classList.add("relay");
  else if (v.sState === "正在加入" || v.sState === "正在连接服务器" || v.sState === "房间已满") state.classList.add("wait");
  document.getElementById("meta").textContent =
    "虚拟网卡  " + (v.sNic || "-") + "\n控制连接  " + (v.sTcp || "-") + "\n转发  " + (v.sMode === "tcp" ? "TCP" : (v.sMode === "udp" ? "UDP" : "-")) + "\n虚拟地址  " + (v.sVirt || "-") + "\n成员  " + (v.sMembers || "-") + "\n本机端口  " + (v.sLocal || "-");
  if (Object.prototype.hasOwnProperty.call(v, "sResult")) {
    const forward = document.getElementById("forward");
    forward.className = "state";
    forward.textContent = v.sResult || "未启动";
    if (v.sResult && v.sResult.indexOf("转发到") === 0) forward.classList.add("direct");
    else if (v.sResult) forward.classList.add("relay");
  }
  if (Object.prototype.hasOwnProperty.call(v, "iSocketChecked")) {
    const socks = document.getElementById("socks");
    if (v.sSocketResult) socks.textContent = v.sSocketResult;
    else if (!v.iSocketChecked) socks.textContent = "尚未检测";
    else socks.textContent = "已建立 " + v.iEstablished + "，FIN_WAIT " + v.iFinWait + "，TIME_WAIT " + v.iTimeWait + "，合计 " + v.iSocketTotal;
  }
  if (v.sMode === "tcp") tcp.checked = true;
  const inside = v.sState === "直连" || v.sState === "服务器转发" || v.sState === "TCP 转发" || v.sState === "房间里还没有别人";
  room.disabled = inside;
  server.disabled = inside;
  port.disabled = inside;
  tcp.disabled = inside;
  join.textContent = inside ? "退出" : "加入";
  join.className = inside ? "leave" : "";
  join.disabled = v.sState === "正在加入" || v.sState === "正在连接服务器" || v.sState === "正在退出";
}
join.addEventListener("click", async () => {
  document.getElementById("err").textContent = "";
  if (join.textContent === "退出") {
    paint({sState: "正在退出"});
    try {
      const err = await window.leave();
      document.getElementById("err").textContent = err || "";
      if (!err) paint({sState: "未加入"});
    } catch (e) {
      document.getElementById("err").textContent = String(e);
      paint({sState: "未加入"});
    }
    return;
  }
  paint({sState: "正在加入"});
  try {
    const err = await window.join(room.value, server.value, port.value, tcp.checked ? "1" : "0");
    document.getElementById("err").textContent = err || "";
    if (err) paint({sState: "未加入"});
  } catch (e) {
    document.getElementById("err").textContent = String(e);
    paint({sState: "未加入"});
  }
});
document.querySelectorAll(".tab").forEach((button) => {
  button.addEventListener("click", () => {
    document.querySelectorAll(".tab").forEach((item) => item.classList.toggle("on", item === button));
    document.getElementById("page-room").hidden = button.dataset.tab !== "room";
    document.getElementById("page-proxy").hidden = button.dataset.tab !== "proxy";
  });
});
document.getElementById("proxy-host").value = __PROXY_HOST__;
document.getElementById("proxy-port").value = __PROXY_PORT__;
function proxyBusy(bBusy) {
  document.getElementById("proxy-apply").disabled = bBusy;
  document.getElementById("proxy-cancel").disabled = bBusy;
  document.getElementById("proxy-count").disabled = bBusy;
}
async function runProxy(fnAction) {
  proxyBusy(true);
  try {
    paint(await fnAction());
  } catch (e) {
    document.getElementById("forward").textContent = String(e);
  }
  proxyBusy(false);
}
document.getElementById("proxy-apply").addEventListener("click", () => {
  const sHost = document.getElementById("proxy-host").value.trim();
  const sPort = document.getElementById("proxy-port").value.trim();
  runProxy(() => window.applyForward(sHost, sPort));
});
document.getElementById("proxy-cancel").addEventListener("click", () => {
  runProxy(() => window.cancelForward());
});
document.getElementById("proxy-count").addEventListener("click", () => {
  const sHost = document.getElementById("proxy-host").value.trim();
  const sPort = document.getElementById("proxy-port").value.trim();
  runProxy(() => window.countSockets(sHost, sPort));
});
setInterval(async () => {
  try {
    paint(await window.roomState());
  } catch (e) {
    document.getElementById("err").textContent = String(e);
  }
}, 400);
paint({sState: "未加入"});
</script>
</body>
</html>)page";
}

inline std::string ClientPage(const std::string& sServer, int iPort, const std::string& sMac, const std::string& sProxy)
{
	std::string sPage = ClientPageSource();
	auto fnPut = [&sPage](const char* pKey, const std::string& sValue)
	{
		std::string sToken = pKey;
		size_t iAt = sPage.find(sToken);
		if (iAt != std::string::npos)
		{
			sPage.replace(iAt, sToken.size(), sValue);
		}
	};
	std::string sProxyHost = "127.0.0.1";
	std::string sProxyPort = "7890";
	size_t iColon = sProxy.rfind(':');
	if (iColon != std::string::npos && iColon > 0 && iColon + 1 < sProxy.size())
	{
		sProxyHost = sProxy.substr(0, iColon);
		sProxyPort = sProxy.substr(iColon + 1);
	}
	fnPut("__SERVER__", QuoteJs(sServer));
	fnPut("__PORT__", QuoteJs(std::to_string(iPort > 0 ? iPort : 17000)));
	fnPut("__MAC__", QuoteJs(sMac));
	fnPut("__PROXY_HOST__", QuoteJs(sProxyHost));
	fnPut("__PROXY_PORT__", QuoteJs(sProxyPort));
	return sPage;
}
