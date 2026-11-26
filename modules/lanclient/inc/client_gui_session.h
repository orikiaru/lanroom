#pragma once
#include <string>

int RunClientWindow(const char* pConfig, const std::string& sServer, int iPort, const std::string& sBind, const std::string& sProxy = "127.0.0.1:7890");
