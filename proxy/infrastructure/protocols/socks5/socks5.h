#pragma once

#include "application/interfaces/i_logger.h"
#include "domain/proxy/connection_id.h"
#include "domain/proxy/proxy_endpoint.h"

namespace dp::infrastructure::socks5
{
    bool TryConnectViaSocks5(domain::SocketHandle sockHandle,
                             const char* buf, int len,
                             const domain::ProxyEndpoint& proxy,
                             application::ILogger& log);

    bool TryReplaceSocks5ReplyWithHttp200(char* buf, int recvedLen, int bufCapacity, int& outLen);
} // namespace dp::infrastructure::socks5
