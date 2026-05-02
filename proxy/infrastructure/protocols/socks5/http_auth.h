#pragma once

#include "domain/proxy/proxy_endpoint.h"

namespace dp::infrastructure::http_auth
{
    bool InjectAuthorization(const char* buf, int len, const domain::ProxyEndpoint& proxy);
} // namespace dp::infrastructure::http_auth
