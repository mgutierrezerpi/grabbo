#pragma once

#include <string>

namespace musicdna {

struct TrackQuery {
    std::string raw;
    std::string title;
    std::string artist;
};

}  // namespace musicdna
