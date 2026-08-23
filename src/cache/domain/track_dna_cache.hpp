#pragma once

#include <string>

#include "shared/domain/result.hpp"

namespace musicdna {

class TrackDnaCache {
   public:
    virtual ~TrackDnaCache() = default;
    virtual Result<std::string> read(const std::string& key) = 0;
    virtual Result<bool> write(const std::string& key, const std::string& json) = 0;
};

}  // namespace musicdna
