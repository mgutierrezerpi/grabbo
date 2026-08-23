#pragma once

#include <filesystem>

#include "audio/domain/pcm_audio.hpp"
#include "shared/domain/result.hpp"

namespace musicdna {

class AudioDecoder {
   public:
    virtual ~AudioDecoder() = default;
    virtual Result<PcmAudio> decode(const std::filesystem::path& input) = 0;
};

}  // namespace musicdna
