#pragma once

#include <string>

namespace xros {
namespace hal {

enum class NetworkInterfaceType {
    None,
    Loopback,
    Ethernet,
    WiFi,
    Cellular,
    Other
};

struct NetworkState {
    bool isConnected = false;
    NetworkInterfaceType type = NetworkInterfaceType::None;
    std::string ipAddress = "0.0.0.0";
    std::string interfaceName = "none";
};

class INetworkService {
public:
    virtual ~INetworkService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    virtual NetworkState getNetworkState() const = 0;
    virtual bool isConnected() const = 0;
};

} // namespace hal
} // namespace xros
