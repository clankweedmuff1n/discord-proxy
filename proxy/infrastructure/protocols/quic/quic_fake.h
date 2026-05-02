#pragma once

#include <cstdint>
#include <vector>

namespace dp::infrastructure::quic
{
    std::vector<uint8_t> BuildFakeInitial();
} // namespace dp::infrastructure::quic
