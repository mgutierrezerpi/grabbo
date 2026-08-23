#include "boundary/json/json_formatter.hpp"

#include <iomanip>
#include <sstream>

namespace musicdna {
namespace {
std::string escape(const std::string& value) {
    std::string result;
    for (const char character : value) {
        switch (character) {
            case '"':
                result += "\\\"";
                break;
            case '\\':
                result += "\\\\";
                break;
            case '\n':
                result += "\\n";
                break;
            case '\r':
                result += "\\r";
                break;
            case '\t':
                result += "\\t";
                break;
            default:
                result += character;
        }
    }
    return result;
}
void number(std::ostringstream& out, double value) {
    out << std::fixed << std::setprecision(6) << value;
}
void optional_number(std::ostringstream& out, const std::optional<double>& value) {
    if (value)
        number(out, *value);
    else
        out << "null";
}
void vector(std::ostringstream& out, const std::vector<double>& values) {
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out << ',';
        number(out, values[i]);
    }
    out << ']';
}
void optional_string(std::ostringstream& out, const std::optional<std::string>& value) {
    if (value)
        out << "\"" << escape(*value) << "\"";
    else
        out << "null";
}
template <typename T>
void optional_value(std::ostringstream& out, const std::optional<T>& value) {
    if (value)
        out << *value;
    else
        out << "null";
}
void optional_boolean(std::ostringstream& out, const std::optional<bool>& value) {
    if (value)
        out << (*value ? "true" : "false");
    else
        out << "null";
}
}  // namespace

std::string format_json(const Track& track, const AudioSample& sample, const TrackDNA& dna) {
    std::ostringstream out;
    out << "{\n  \"schema_version\": " << dna.schema_version << ",\n  \"analyzer\": {\"name\": \""
        << escape(dna.analyzer_name) << "\", \"version\": \"" << escape(dna.analyzer_version)
        << "\"},\n";
    out << "  \"track\": {\"title\": \"" << escape(track.title) << "\", \"artist\": \""
        << escape(track.artist) << "\", \"album\": ";
    if (track.album)
        out << "\"" << escape(*track.album) << "\"";
    else
        out << "null";
    out << ", \"isrc\": ";
    if (track.isrc)
        out << "\"" << escape(*track.isrc) << "\"";
    else
        out << "null";
    out << ", \"catalog\": {\"genre\": ";
    optional_string(out, track.genre);
    out << ", \"release_date\": ";
    optional_string(out, track.release_date);
    out << ", \"label\": ";
    optional_string(out, track.label);
    out << ", \"album_upc\": ";
    optional_string(out, track.album_upc);
    out << ", \"duration_seconds\": ";
    if (track.duration_ms)
        out << *track.duration_ms / 1000;
    else
        out << "null";
    out << ", \"track_position\": ";
    optional_value(out, track.track_position);
    out << ", \"disk_number\": ";
    optional_value(out, track.disk_number);
    out << ", \"popularity_rank\": ";
    optional_value(out, track.popularity_rank);
    out << ", \"explicit_lyrics\": ";
    optional_boolean(out, track.explicit_lyrics);
    out << ", \"deezer_url\": ";
    optional_string(out, track.deezer_url);
    out << ", \"album_cover_url\": ";
    optional_string(out, track.album_cover_url);
    out << ", \"artist_fan_count\": ";
    optional_value(out, track.artist_fan_count);
    out << ", \"artist_picture_url\": ";
    optional_string(out, track.artist_picture_url);
    out << "}},\n";
    out << "  \"sample\": {\"provider\": \"" << escape(sample.provider)
        << "\", \"duration_seconds\": " << sample.duration_seconds << "},\n";
    out << "  \"analysis\": {\n    \"rhythm\": {\"bpm\": ";
    number(out, dna.bpm);
    out << ", \"bpm_confidence\": ";
    number(out, dna.bpm_confidence);
    out << ", \"bpm_half_time\": ";
    number(out, dna.bpm_half_time);
    out << ", \"bpm_double_time\": ";
    number(out, dna.bpm_double_time);
    out << ", \"onset_rate\": ";
    number(out, dna.onset_rate);
    out << ", \"beat_count\": " << dna.beat_count << "},\n";
    out << "    \"tonality\": {\"key\": \"" << dna.key << "\", \"mode\": \"" << dna.mode
        << "\", \"key_strength\": ";
    number(out, dna.key_strength);
    out << "},\n";
    out << "    \"dynamics\": {\"integrated_loudness_lufs\": ";
    number(out, dna.integrated_loudness_lufs);
    out << ", \"rms_energy\": ";
    number(out, dna.rms_energy);
    out << ", \"peak_amplitude\": ";
    number(out, dna.peak_amplitude);
    out << ", \"crest_factor\": ";
    number(out, dna.crest_factor);
    out << ", \"dynamic_range_db\": ";
    optional_number(out, dna.dynamic_range_db);
    out << "},\n";
    out << "    \"spectrum\": {\"spectral_centroid_hz\": ";
    number(out, dna.spectral_centroid_hz);
    out << ", \"spectral_rolloff_hz\": ";
    number(out, dna.spectral_rolloff_hz);
    out << ", \"spectral_flux\": ";
    number(out, dna.spectral_flux);
    out << ", \"spectral_entropy\": ";
    number(out, dna.spectral_entropy);
    out << ", \"spectral_bandwidth_hz\": ";
    number(out, dna.spectral_bandwidth_hz);
    out << ", \"spectral_flatness\": ";
    number(out, dna.spectral_flatness);
    out << ", \"zero_crossing_rate\": ";
    number(out, dna.zero_crossing_rate);
    out << ", \"dissonance\": ";
    optional_number(out, dna.dissonance);
    out << "},\n";
    out << "    \"timbre\": {\"mfcc_mean\": ";
    vector(out, dna.mfcc_mean);
    out << ", \"mfcc_variance\": ";
    vector(out, dna.mfcc_variance);
    out << "}\n  }\n}";
    return out.str();
}

std::string format_error_json(const Error& error) {
    return "{\"error\":{\"code\":\"" + escape(error.code) + "\",\"message\":\"" +
           escape(error.message) + "\"}}";
}
}  // namespace musicdna
