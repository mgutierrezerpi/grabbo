#pragma once

#include "audio/domain/audio_decoder.hpp"

namespace musicdna {

class FfmpegAudioDecoder final : public AudioDecoder {
   public:
    Result<PcmAudio> decode(const std::filesystem::path& input) override;
};

}  // namespace musicdna
