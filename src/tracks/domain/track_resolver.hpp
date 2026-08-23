#pragma once

#include "shared/domain/result.hpp"
#include "tracks/domain/track.hpp"
#include "tracks/domain/track_query.hpp"

namespace musicdna {

class TrackResolver {
   public:
    virtual ~TrackResolver() = default;
    virtual Result<Track> resolve(const TrackQuery& query) = 0;
};

}  // namespace musicdna
