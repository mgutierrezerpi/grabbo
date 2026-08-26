#pragma once

#include <vector>

#include "samples/domain/audio_sample_resolver.hpp"
#include "shared/domain/result.hpp"
#include "tracks/domain/track.hpp"
namespace musicdna {
class ApplePreviewResolver {
   public:
    Result<AudioSample> resolve(const Track& track) const;
    Result<std::vector<Track>> uruguay_chart_tracks(int limit = 20) const;
};
}  // namespace musicdna
