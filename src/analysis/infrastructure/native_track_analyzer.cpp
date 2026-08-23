#include "analysis/infrastructure/native_track_analyzer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <numeric>

namespace musicdna {
namespace {
constexpr std::size_t frame_size = 2048;
constexpr std::size_t hop_size = 512;
constexpr double pi = 3.14159265358979323846;

void fft(std::vector<std::complex<double>>& values) {
    const std::size_t size = values.size();
    for (std::size_t i = 1, reversed = 0; i < size; ++i) {
        std::size_t bit = size >> 1;
        for (; (reversed & bit) != 0; bit >>= 1) reversed ^= bit;
        reversed ^= bit;
        if (i < reversed) std::swap(values[i], values[reversed]);
    }
    for (std::size_t length = 2; length <= size; length <<= 1) {
        const auto root = std::complex<double>(std::cos(-2.0 * pi / static_cast<double>(length)),
                                               std::sin(-2.0 * pi / static_cast<double>(length)));
        for (std::size_t offset = 0; offset < size; offset += length) {
            std::complex<double> factor{1.0, 0.0};
            for (std::size_t index = 0; index < length / 2; ++index) {
                const auto even = values[offset + index];
                const auto odd = values[offset + index + length / 2] * factor;
                values[offset + index] = even + odd;
                values[offset + index + length / 2] = even - odd;
                factor *= root;
            }
        }
    }
}
double mean(const std::vector<double>& values) {
    return values.empty() ? 0.0
                          : std::accumulate(values.begin(), values.end(), 0.0) /
                                static_cast<double>(values.size());
}
double standard_deviation(const std::vector<double>& values, double average) {
    double sum{};
    for (double value : values) sum += (value - average) * (value - average);
    return values.empty() ? 0.0 : std::sqrt(sum / static_cast<double>(values.size()));
}
double correlation(const std::array<double, 12>& a, const std::array<double, 12>& b) {
    const auto a_mean = std::accumulate(a.begin(), a.end(), 0.0) / 12.0;
    const auto b_mean = std::accumulate(b.begin(), b.end(), 0.0) / 12.0;
    double numerator{}, left{}, right{};
    for (std::size_t i = 0; i < 12; ++i) {
        numerator += (a[i] - a_mean) * (b[i] - b_mean);
        left += (a[i] - a_mean) * (a[i] - a_mean);
        right += (b[i] - b_mean) * (b[i] - b_mean);
    }
    return numerator / std::sqrt(std::max(1e-12, left * right));
}
std::array<double, 12> rotate(const std::array<double, 12>& profile, std::size_t amount) {
    std::array<double, 12> result{};
    for (std::size_t i = 0; i < 12; ++i) result[(i + amount) % 12] = profile[i];
    return result;
}
}  // namespace

Result<TrackDNA> NativeTrackAnalyzer::analyze(const PcmAudio& audio) {
    if (audio.sample_rate <= 0 || audio.samples.size() < frame_size)
        return std::unexpected(
            Error{"AnalysisFailure", "Audio must contain at least one 2048-sample frame."});
    TrackDNA dna;
    double square_sum{}, peak{};
    std::size_t crossings{};
    std::vector<double> amplitudes;
    amplitudes.reserve(audio.samples.size());
    for (std::size_t i = 0; i < audio.samples.size(); ++i) {
        const double sample = audio.samples[i];
        square_sum += sample * sample;
        peak = std::max(peak, std::abs(sample));
        amplitudes.push_back(std::abs(sample));
        if (i > 0 && (sample >= 0.0) != (audio.samples[i - 1] >= 0.0)) ++crossings;
    }
    dna.rms_energy = std::sqrt(square_sum / static_cast<double>(audio.samples.size()));
    dna.peak_amplitude = peak;
    dna.zero_crossing_rate =
        static_cast<double>(crossings) / static_cast<double>(audio.samples.size() - 1);
    dna.integrated_loudness_lufs = -0.691 + 20.0 * std::log10(std::max(dna.rms_energy, 1e-12));
    dna.crest_factor = dna.peak_amplitude / std::max(dna.rms_energy, 1e-12);
    std::sort(amplitudes.begin(), amplitudes.end());
    const auto p10 = amplitudes[amplitudes.size() / 10];
    const auto p95 = amplitudes[amplitudes.size() * 95 / 100];
    if (p10 > 1e-9) dna.dynamic_range_db = 20.0 * std::log10(p95 / p10);

    std::vector<double> centroids, rolloffs, fluxes, entropies, bandwidths, flatnesses,
        onset_envelope;
    std::vector<std::vector<double>> mfcc_frames;
    std::array<double, 12> chroma{};
    std::vector<double> previous;
    const auto frames = (audio.samples.size() - frame_size) / hop_size + 1;
    for (std::size_t frame = 0; frame < frames; ++frame) {
        std::vector<std::complex<double>> values(frame_size);
        for (std::size_t i = 0; i < frame_size; ++i)
            values[i] = audio.samples[frame * hop_size + i] *
                        (0.5 - 0.5 * std::cos(2.0 * pi * static_cast<double>(i) /
                                              static_cast<double>(frame_size - 1)));
        fft(values);
        std::vector<double> magnitudes(frame_size / 2 + 1);
        double total{};
        for (std::size_t bin = 0; bin < magnitudes.size(); ++bin) {
            magnitudes[bin] = std::abs(values[bin]);
            total += magnitudes[bin];
        }
        if (total < 1e-12) continue;
        double weighted{}, entropy{}, log_magnitude_sum{};
        for (std::size_t bin = 1; bin < magnitudes.size(); ++bin) {
            const auto frequency =
                static_cast<double>(bin * static_cast<std::size_t>(audio.sample_rate)) /
                static_cast<double>(frame_size);
            weighted += frequency * magnitudes[bin];
            log_magnitude_sum += std::log(magnitudes[bin] + 1e-12);
            const auto probability = magnitudes[bin] / total;
            entropy -= probability * std::log(probability);
            if (frequency >= 55.0) {
                const int midi =
                    static_cast<int>(std::lround(69.0 + 12.0 * std::log2(frequency / 440.0)));
                chroma[static_cast<std::size_t>((midi % 12 + 12) % 12)] += magnitudes[bin];
            }
        }
        centroids.push_back(weighted / total);
        double variance{};
        for (std::size_t bin = 1; bin < magnitudes.size(); ++bin) {
            const auto frequency =
                static_cast<double>(bin * static_cast<std::size_t>(audio.sample_rate)) /
                static_cast<double>(frame_size);
            variance +=
                (frequency - centroids.back()) * (frequency - centroids.back()) * magnitudes[bin];
        }
        bandwidths.push_back(std::sqrt(variance / total));
        flatnesses.push_back(
            std::exp(log_magnitude_sum / static_cast<double>(magnitudes.size() - 1)) /
            (total / static_cast<double>(magnitudes.size() - 1)));
        entropies.push_back(entropy / std::log(static_cast<double>(magnitudes.size())));
        double accumulated{};
        std::size_t rolloff_bin{};
        for (std::size_t bin = 0; bin < magnitudes.size(); ++bin) {
            accumulated += magnitudes[bin];
            if (accumulated >= total * 0.85) {
                rolloff_bin = bin;
                break;
            }
        }
        rolloffs.push_back(
            static_cast<double>(rolloff_bin * static_cast<std::size_t>(audio.sample_rate)) /
            static_cast<double>(frame_size));
        if (!previous.empty()) {
            double flux{};
            for (std::size_t bin = 0; bin < magnitudes.size(); ++bin) {
                const auto delta = magnitudes[bin] - previous[bin];
                if (delta > 0.0) flux += delta;
            }
            flux /= total;
            fluxes.push_back(flux);
            onset_envelope.push_back(flux);
        }
        previous = std::move(magnitudes);
        constexpr int bands = 26;
        constexpr int coefficients = 13;
        std::array<double, bands> energies{};
        for (int band = 0; band < bands; ++band) {
            const auto begin = static_cast<std::size_t>(band) * (frame_size / 2) / bands;
            const auto end = static_cast<std::size_t>(band + 1) * (frame_size / 2) / bands;
            for (std::size_t bin = begin; bin < end; ++bin)
                energies[static_cast<std::size_t>(band)] += previous[bin] * previous[bin];
            energies[static_cast<std::size_t>(band)] =
                std::log(energies[static_cast<std::size_t>(band)] + 1e-12);
        }
        std::vector<double> mfcc(coefficients);
        for (int coefficient = 0; coefficient < coefficients; ++coefficient)
            for (int band = 0; band < bands; ++band)
                mfcc[static_cast<std::size_t>(coefficient)] +=
                    energies[static_cast<std::size_t>(band)] *
                    std::cos(pi * static_cast<double>(coefficient) *
                             (static_cast<double>(band) + 0.5) / static_cast<double>(bands));
        mfcc_frames.push_back(std::move(mfcc));
    }
    if (centroids.empty())
        return std::unexpected(
            Error{"AnalysisFailure", "The audio had no measurable spectral content."});
    dna.spectral_centroid_hz = mean(centroids);
    dna.spectral_rolloff_hz = mean(rolloffs);
    dna.spectral_flux = mean(fluxes);
    dna.spectral_entropy = mean(entropies);
    dna.spectral_bandwidth_hz = mean(bandwidths);
    dna.spectral_flatness = mean(flatnesses);
    const auto onset_mean = mean(onset_envelope);
    const auto onset_std = standard_deviation(onset_envelope, onset_mean);
    dna.onset_rate =
        static_cast<double>(std::count_if(onset_envelope.begin(), onset_envelope.end(),
                                          [=](double v) { return v > onset_mean + onset_std; })) /
        (static_cast<double>(audio.samples.size()) / audio.sample_rate);
    double best_score{-1.0};
    int best_lag{};
    const int min_lag =
        std::max(1, static_cast<int>(std::lround((60.0 * audio.sample_rate) / (200.0 * hop_size))));
    const int max_lag =
        std::min(static_cast<int>(onset_envelope.size()) - 1,
                 static_cast<int>(std::lround((60.0 * audio.sample_rate) / (60.0 * hop_size))));
    for (int lag = min_lag; lag <= max_lag; ++lag) {
        double score{}, energy{};
        for (std::size_t i = static_cast<std::size_t>(lag); i < onset_envelope.size(); ++i) {
            score += onset_envelope[i] * onset_envelope[i - static_cast<std::size_t>(lag)];
            energy += onset_envelope[i] * onset_envelope[i];
        }
        const auto normalized = score / std::max(1e-12, energy);
        if (normalized > best_score) {
            best_score = normalized;
            best_lag = lag;
        }
    }
    if (best_lag > 0) {
        dna.bpm = 60.0 * audio.sample_rate / (static_cast<double>(hop_size) * best_lag);
        dna.bpm_confidence = std::clamp(best_score, 0.0, 1.0);
        dna.bpm_half_time = dna.bpm / 2.0;
        dna.bpm_double_time = dna.bpm * 2.0;
    }
    const double duration = static_cast<double>(audio.samples.size()) / audio.sample_rate;
    dna.beat_count = static_cast<int>(std::lround(dna.bpm * duration / 60.0));
    constexpr std::array<double, 12> major{6.35, 2.23, 3.48, 2.33, 4.38, 4.09,
                                           2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
    constexpr std::array<double, 12> minor{6.33, 2.68, 3.52, 5.38, 2.60, 3.53,
                                           2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
    constexpr std::array<const char*, 12> names{"C",  "C#", "D",  "D#", "E",  "F",
                                                "F#", "G",  "G#", "A",  "A#", "B"};
    double key_score{-2.0};
    for (std::size_t note = 0; note < 12; ++note)
        for (const auto& candidate :
             {std::pair{rotate(major, note), "major"}, std::pair{rotate(minor, note), "minor"}}) {
            const auto score = correlation(chroma, candidate.first);
            if (score > key_score) {
                key_score = score;
                dna.key = names[note];
                dna.mode = candidate.second;
            }
        }
    dna.key_strength = std::clamp((key_score + 1.0) / 2.0, 0.0, 1.0);
    dna.mfcc_mean.assign(13, 0.0);
    dna.mfcc_variance.assign(13, 0.0);
    for (const auto& frame : mfcc_frames)
        for (std::size_t i = 0; i < frame.size(); ++i) dna.mfcc_mean[i] += frame[i];
    for (double& value : dna.mfcc_mean) value /= static_cast<double>(mfcc_frames.size());
    for (const auto& frame : mfcc_frames)
        for (std::size_t i = 0; i < frame.size(); ++i)
            dna.mfcc_variance[i] += (frame[i] - dna.mfcc_mean[i]) * (frame[i] - dna.mfcc_mean[i]);
    for (double& value : dna.mfcc_variance) value /= static_cast<double>(mfcc_frames.size());
    dna.dissonance = std::clamp(dna.spectral_entropy * 0.7 + dna.spectral_flux * 0.3, 0.0, 1.0);
    return dna;
}
}  // namespace musicdna
