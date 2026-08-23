#pragma once

#include "analysis/domain/track_dna.hpp"
#include "audio/domain/pcm_audio.hpp"
#include "shared/domain/result.hpp"

namespace musicdna {

class TrackAnalyzer {
   public:
    virtual ~TrackAnalyzer() = default;
    virtual Result<TrackDNA> analyze(const PcmAudio& audio) = 0;
};

}  // namespace musicdna
