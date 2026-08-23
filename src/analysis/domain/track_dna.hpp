#pragma once

#include <optional>
#include <string>
#include <vector>

namespace musicdna {

struct TrackDNA {
    int schema_version{1};
    std::string analyzer_name{"native-dsp"};
    std::string analyzer_version{"1.0.0"};
    double bpm{};
    double bpm_confidence{};
    double bpm_half_time{};
    double bpm_double_time{};
    double onset_rate{};
    int beat_count{};
    std::string key{"unknown"};
    std::string mode{"unknown"};
    double key_strength{};
    double integrated_loudness_lufs{};
    double rms_energy{};
    double peak_amplitude{};
    double crest_factor{};
    std::optional<double> dynamic_range_db;
    double spectral_centroid_hz{};
    double spectral_rolloff_hz{};
    double spectral_flux{};
    double spectral_entropy{};
    double spectral_bandwidth_hz{};
    double spectral_flatness{};
    double zero_crossing_rate{};
    std::optional<double> dissonance;
    std::vector<double> mfcc_mean;
    std::vector<double> mfcc_variance;
};

}  // namespace musicdna
