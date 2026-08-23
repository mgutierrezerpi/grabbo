#pragma once

#include "analysis/track_dna.hpp"
#include "audio/pcm_audio.hpp"
#include "common/result.hpp"

namespace musicdna {

class TrackAnalyzer {
   public:
    virtual ~TrackAnalyzer() = default;
    virtual Result<TrackDNA> analyze(const PcmAudio& audio) = 0;
};

}  // namespace musicdna
