#include "audio/infrastructure/ffmpeg_audio_decoder.hpp"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace musicdna {
namespace {
std::string shell_quote(const std::filesystem::path& value) {
    const auto text = value.string();
    std::string quoted{"'"};
    for (const char character : text)
        quoted += character == '\'' ? "'\\\"'\\\"'" : std::string(1, character);
    return quoted + "'";
}
}  // namespace

Result<PcmAudio> FfmpegAudioDecoder::decode(const std::filesystem::path& input) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto output =
        std::filesystem::temp_directory_path() / ("musicdna-" + std::to_string(stamp) + ".f32");
    const auto command = "ffmpeg -v error -y -i " + shell_quote(input) +
                         " -ac 1 -ar 44100 -f f32le " + shell_quote(output);
    if (std::system(command.c_str()) != 0) {
        std::filesystem::remove(output);
        return std::unexpected(Error{"DecodeFailure", "FFmpeg could not decode the audio sample."});
    }
    std::ifstream stream(output, std::ios::binary | std::ios::ate);
    if (!stream) return std::unexpected(Error{"DecodeFailure", "FFmpeg produced no PCM output."});
    const auto bytes = stream.tellg();
    if (bytes <= 0 || bytes % static_cast<std::streamoff>(sizeof(float)) != 0) {
        std::filesystem::remove(output);
        return std::unexpected(Error{"DecodeFailure", "Decoded PCM output was invalid."});
    }
    PcmAudio audio;
    audio.samples.resize(static_cast<std::size_t>(bytes) / sizeof(float));
    stream.seekg(0);
    stream.read(reinterpret_cast<char*>(audio.samples.data()), bytes);
    std::filesystem::remove(output);
    if (!stream)
        return std::unexpected(Error{"DecodeFailure", "Could not read decoded PCM output."});
    return audio;
}

}  // namespace musicdna
