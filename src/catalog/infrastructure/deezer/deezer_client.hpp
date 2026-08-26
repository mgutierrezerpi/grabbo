#pragma once

#include <string>
#include <vector>

#include "samples/domain/audio_sample_resolver.hpp"
#include "shared/domain/result.hpp"
#include "tracks/domain/track_resolver.hpp"

namespace musicdna {

class DeezerClient final : public TrackResolver, public AudioSampleResolver {
   public:
    Result<std::vector<Track>> search(const std::string& query);
    Result<std::vector<Track>> chart_tracks(int limit = 100);
    Result<Track> details(const Track& track);
    Result<Track> resolve(const TrackQuery& query) override;
    Result<AudioSample> resolve(const Track& track) override;
};

}  // namespace musicdna
