#pragma once

#include "samples/domain/audio_sample.hpp"
#include "shared/domain/result.hpp"
#include "tracks/domain/track.hpp"

namespace musicdna {

class AudioSampleResolver {
   public:
    virtual ~AudioSampleResolver() = default;
    virtual Result<AudioSample> resolve(const Track& track) = 0;
};

}  // namespace musicdna
