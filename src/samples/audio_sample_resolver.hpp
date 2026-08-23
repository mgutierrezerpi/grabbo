#pragma once

#include "common/result.hpp"
#include "samples/audio_sample.hpp"
#include "tracks/track.hpp"

namespace musicdna {

class AudioSampleResolver {
   public:
    virtual ~AudioSampleResolver() = default;
    virtual Result<AudioSample> resolve(const Track& track) = 0;
};

}  // namespace musicdna
