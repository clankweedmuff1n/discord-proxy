#pragma once

#include "application/interfaces/i_config_provider.h"
#include "application/interfaces/i_logger.h"
#include "domain/proxy/connection_id.h"

struct sockaddr;

namespace dp::infrastructure::udp_bypass
{
    bool SendFakePayload(domain::SocketHandle sock,
                         const sockaddr* to, int toLen,
                         const application::UdpSettings& udp,
                         application::ILogger& log);
} // namespace dp::infrastructure::udp_bypass
