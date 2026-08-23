#pragma once

#include "analysis/track_analyzer.hpp"

namespace musicdna {

class NativeTrackAnalyzer final : public TrackAnalyzer {
   public:
    Result<TrackDNA> analyze(const PcmAudio& audio) override;
};

}  // namespace musicdna
