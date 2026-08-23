#pragma once

#include <string>

namespace musicdna {

struct AudioSample {
    std::string provider;
    std::string content_type;
    std::string source_url;
    int duration_seconds{};
};

}  // namespace musicdna
