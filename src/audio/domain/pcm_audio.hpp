#pragma once

#include <vector>

namespace musicdna {

struct PcmAudio {
    int sample_rate{44100};
    std::vector<float> samples;
};

}  // namespace musicdna
