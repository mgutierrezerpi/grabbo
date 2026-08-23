#pragma once

#include "common/result.hpp"
#include "tracks/track.hpp"
#include "tracks/track_query.hpp"

namespace musicdna {

class TrackResolver {
   public:
    virtual ~TrackResolver() = default;
    virtual Result<Track> resolve(const TrackQuery& query) = 0;
};

}  // namespace musicdna
