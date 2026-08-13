#pragma once

#include <string>
#include <cstdint>

namespace xros {
namespace hal {

struct StorageInfo {
    std::string mountPath;
    uint64_t totalBytes = 0;
    uint64_t freeBytes  = 0;
    bool isReadOnly     = false;
};

class IStorageService {
public:
    virtual ~IStorageService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    virtual StorageInfo getStorageInfo(const std::string& path = "/") const = 0;
    virtual bool isPathWritable(const std::string& path) const = 0;
};

} // namespace hal
} // namespace xros
