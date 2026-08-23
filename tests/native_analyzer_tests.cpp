#include <cmath>
#include <iostream>
#include <numbers>

#include "analysis/infrastructure/native_track_analyzer.hpp"

int main() {
    musicdna::PcmAudio audio;
    audio.sample_rate = 44100;
    audio.samples.assign(44100 * 8, 0.0F);
    for (int beat = 0; beat < 16; ++beat)
        for (int i = 0; i < 600; ++i) {
            const auto index = beat * 22050 + i;
            if (index < static_cast<int>(audio.samples.size()))
                audio.samples[static_cast<std::size_t>(index)] = static_cast<float>(
                    0.8 * std::sin(2.0 * std::numbers::pi * 440.0 * i / audio.sample_rate));
        }
    musicdna::NativeTrackAnalyzer analyzer;
    const auto result = analyzer.analyze(audio);
    if (!result) {
        std::cerr << result.error().message << '\n';
        return 1;
    }
    if (result->spectral_centroid_hz <= 0.0 || result->rms_energy <= 0.0 ||
        result->mfcc_mean.size() != 13 || result->bpm < 50.0 || result->bpm > 220.0) {
        std::cerr << "Analyzer returned implausible synthetic-fixture values\n";
        return 1;
    }
    return 0;
}
