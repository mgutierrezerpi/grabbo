#include "track_analysis/application/analyze_track_handler.hpp"

#include <curl/curl.h>

#include <cctype>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "analysis/infrastructure/native_track_analyzer.hpp"
#include "audio/infrastructure/ffmpeg_audio_decoder.hpp"
#include "boundary/json/json_formatter.hpp"
#include "cache/infrastructure/filesystem_track_dna_cache.hpp"
#include "catalog/infrastructure/deezer/deezer_client.hpp"
#include "samples/infrastructure/apple/apple_preview_resolver.hpp"

namespace musicdna {
namespace {
size_t write_file(char* contents, size_t size, size_t count, void* user_data) {
    return std::fwrite(contents, size, count, static_cast<FILE*>(user_data));
}
Result<std::filesystem::path> download_preview(const AudioSample& sample) {
    const auto path =
        std::filesystem::temp_directory_path() /
        ("musicdna-preview-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".mp3");
    FILE* file = std::fopen(path.c_str(), "wb");
    if (!file)
        return std::unexpected(
            Error{"DownloadFailure", "Could not create a temporary preview file."});
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::fclose(file);
        std::filesystem::remove(path);
        return std::unexpected(Error{"DownloadFailure", "Could not initialize the HTTP client."});
    }
    curl_easy_setopt(curl, CURLOPT_URL, sample.source_url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 45L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_file);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "musicdna/0.1");
    const auto status = curl_easy_perform(curl);
    long http_status{};
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_easy_cleanup(curl);
    std::fclose(file);
    if (status != CURLE_OK || http_status >= 400) {
        std::filesystem::remove(path);
        return std::unexpected(Error{"DownloadFailure", "Could not download the audio preview."});
    }
    return path;
}
std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    const auto last = text.find_last_not_of(" \t");
    return first == std::string::npos ? "" : text.substr(first, last - first + 1);
}
TrackQuery parse_query(const std::string& value) {
    const auto separator = value.find(" - ");
    if (separator == std::string::npos) return TrackQuery{value, "", ""};
    return TrackQuery{value, trim(value.substr(separator + 3)), trim(value.substr(0, separator))};
}
void log(const AnalyzeOptions& options, const std::string& message) {
    if (options.verbose) std::cerr << "musicdna: " << message << '\n';
}
Result<std::string> analyze(const Track& track, const AudioSample& sample,
                            const std::filesystem::path& input, const std::string& identity,
                            const AnalyzeOptions& options) {
    FilesystemTrackDnaCache cache(default_cache_directory());
    const auto key = cache_key_for(identity);
    if (!options.no_cache) {
        auto cached = cache.read(key);
        if (cached) {
            log(options, "cache hit");
            return *cached;
        }
        log(options, "cache miss");
    }
    FfmpegAudioDecoder decoder;
    auto audio = decoder.decode(input);
    if (!audio) return std::unexpected(audio.error());
    log(options, "decoded " + std::to_string(audio->samples.size()) + " PCM samples");
    NativeTrackAnalyzer analyzer;
    auto dna = analyzer.analyze(*audio);
    if (!dna) return std::unexpected(dna.error());
    const auto json = format_json(track, sample, *dna);
    if (!options.no_cache) {
        auto wrote = cache.write(key, json);
        if (!wrote) return std::unexpected(wrote.error());
    }
    return json;
}
}  // namespace

Result<std::string> AnalyzeTrackHandler::analyze_query(const std::string& query,
                                                       const AnalyzeOptions& options) const {
    if (trim(query).empty())
        return std::unexpected(
            Error{"InvalidQuery", "Provide a non-empty song title, preferably as Artist - Title."});
    DeezerClient deezer;
    log(options, "resolving track");
    auto track = deezer.resolve(parse_query(query));
    if (!track) return std::unexpected(track.error());
    return analyze_track(*track, options);
}

Result<std::vector<Track>> AnalyzeTrackHandler::search_tracks(const std::string& query) const {
    if (trim(query).empty())
        return std::unexpected(Error{"InvalidQuery", "Provide a non-empty song title."});
    DeezerClient deezer;
    const auto candidates = deezer.search(query);
    if (!candidates) return std::unexpected(candidates.error());
    std::vector<Track> previewable;
    for (const auto& track : *candidates) {
        if (deezer.resolve(track)) previewable.push_back(track);
    }
    if (previewable.empty())
        return std::unexpected(Error{"SampleUnavailable",
                                     "Deezer found matches, but none has an analyzable preview."});
    return previewable;
}

Result<std::string> AnalyzeTrackHandler::analyze_track(const Track& track,
                                                       const AnalyzeOptions& options) const {
    DeezerClient deezer;
    Track selected = track;
    if (auto detailed_track = deezer.details(track); detailed_track) selected = *detailed_track;
    log(options, "selected " + selected.artist + " - " + selected.title);
    FilesystemTrackDnaCache cache(default_cache_directory());
    const auto identity = selected.isrc ? *selected.isrc : "deezer:" + selected.provider_track_id;
    if (!options.no_cache) {
        auto cached = cache.read(cache_key_for(identity));
        if (cached) {
            log(options, "cache hit");
            return *cached;
        }
    }
    auto sample = deezer.resolve(selected);
    if (!sample) {
        ApplePreviewResolver apple;
        sample = apple.resolve(selected);
        if (!sample) return std::unexpected(sample.error());
    }
    log(options, "downloading preview");
    auto file = download_preview(*sample);
    if (!file) return std::unexpected(file.error());
    auto result = analyze(selected, *sample, *file, identity, options);
    std::filesystem::remove(*file);
    return result;
}

Result<std::string> AnalyzeTrackHandler::analyze_file(const std::filesystem::path& file,
                                                      const AnalyzeOptions& options) const {
    if (!std::filesystem::is_regular_file(file))
        return std::unexpected(
            Error{"InvalidFile", "The supplied path is not a readable audio file."});
    const auto canonical = std::filesystem::absolute(file).string();
    Track track{.title = file.stem().string(),
                .artist = "local file",
                .provider_track_id = canonical,
                .duration_ms = std::nullopt};
    AudioSample sample{"local", "unknown", canonical, 0};
    return analyze(track, sample, file,
                   "file:" + canonical + ":" + std::to_string(std::filesystem::file_size(file)),
                   options);
}
}  // namespace musicdna
