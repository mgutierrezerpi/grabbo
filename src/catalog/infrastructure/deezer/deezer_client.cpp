#include "catalog/infrastructure/deezer/deezer_client.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <cctype>
#include <numeric>
#include <regex>
#include <sstream>
#include <vector>

namespace musicdna {
namespace {
size_t append_response(char* contents, size_t size, size_t count, void* user_data) {
    auto* response = static_cast<std::string*>(user_data);
    response->append(contents, size * count);
    return size * count;
}
Result<std::string> get(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl)
        return std::unexpected(Error{"ProviderFailure", "Could not initialize the HTTP client."});
    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append_response);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "musicdna/0.1");
    const CURLcode status = curl_easy_perform(curl);
    long http_status{};
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_easy_cleanup(curl);
    if (status != CURLE_OK || http_status >= 400)
        return std::unexpected(Error{"ProviderFailure", "Deezer lookup request failed."});
    return response;
}
std::string normalize(const std::string& text) {
    std::string result;
    for (const char character : text) {
        const auto byte = static_cast<unsigned char>(character);
        if (std::isalnum(byte)) result += static_cast<char>(std::tolower(byte));
    }
    return result;
}
std::size_t edit_distance(const std::string& left, const std::string& right) {
    std::vector<std::size_t> previous(right.size() + 1);
    std::iota(previous.begin(), previous.end(), 0);
    for (std::size_t left_index = 0; left_index < left.size(); ++left_index) {
        std::vector<std::size_t> current(right.size() + 1);
        current[0] = left_index + 1;
        for (std::size_t right_index = 0; right_index < right.size(); ++right_index) {
            const auto substitution_cost = left[left_index] == right[right_index] ? 0U : 1U;
            current[right_index + 1] =
                std::min({previous[right_index + 1] + 1, current[right_index] + 1,
                          previous[right_index] + substitution_cost});
        }
        previous = std::move(current);
    }
    return previous.back();
}
int match_score(const std::string& candidate, const std::string& requested) {
    if (requested.empty()) return 0;
    if (candidate == requested) return 4;
    if (candidate.find(requested) != std::string::npos ||
        requested.find(candidate) != std::string::npos)
        return 2;
    const auto tolerance = std::max<std::size_t>(1, requested.size() / 10);
    return edit_distance(candidate, requested) <= tolerance ? 3 : -1;
}
std::string url_encode(const std::string& text) {
    CURL* curl = curl_easy_init();
    char* encoded = curl_easy_escape(curl, text.c_str(), static_cast<int>(text.size()));
    std::string result(encoded == nullptr ? "" : encoded);
    if (encoded) curl_free(encoded);
    curl_easy_cleanup(curl);
    return result;
}
std::optional<std::string> match_string(const std::string& object, const std::string& field) {
    const std::regex pattern{"\\\"" + field + "\\\"\\s*:\\s*\\\"([^\\\"]*)\\\""};
    std::smatch match;
    if (std::regex_search(object, match, pattern)) {
        std::string value = match[1].str();
        std::string decoded;
        for (std::size_t i = 0; i < value.size(); ++i) {
            if (value[i] == '\\' && i + 1 < value.size()) {
                const char escaped = value[++i];
                decoded += escaped == 'n'   ? '\n'
                           : escaped == 'r' ? '\r'
                           : escaped == 't' ? '\t'
                                            : escaped;
            } else
                decoded += value[i];
        }
        return decoded;
    }
    return std::nullopt;
}
std::optional<std::int64_t> match_number(const std::string& object, const std::string& field) {
    const std::regex pattern{"\\\"" + field + "\\\"\\s*:\\s*([0-9]+)"};
    std::smatch match;
    if (std::regex_search(object, match, pattern)) return std::stoll(match[1].str());
    return std::nullopt;
}
std::optional<bool> match_boolean(const std::string& object, const std::string& field) {
    const std::regex pattern{"\\\"" + field + "\\\"\\s*:\\s*(true|false)"};
    std::smatch match;
    if (std::regex_search(object, match, pattern)) return match[1].str() == "true";
    return std::nullopt;
}
}  // namespace

Result<Track> DeezerClient::resolve(const TrackQuery& query) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    auto candidates = search(query.raw);
    if (!candidates) return std::unexpected(candidates.error());
    Track best;
    int best_score{-1};
    bool tied{};
    for (const auto& candidate : *candidates) {
        const auto normalized_title = normalize(candidate.title);
        const auto requested_title = normalize(query.title);
        const auto normalized_artist = normalize(candidate.artist);
        const auto requested_artist = normalize(query.artist);
        const auto title_score = match_score(normalized_title, requested_title);
        const auto artist_score = match_score(normalized_artist, requested_artist);
        if (title_score < 0 || artist_score < 0) continue;
        const int score = title_score + artist_score;
        if (score > best_score) {
            best_score = score;
            tied = false;
            best = candidate;
        } else if (score == best_score && best_score > 0) {
            tied = true;
        }
    }
    if (best_score < 0)
        return std::unexpected(
            Error{"TrackNotFound", "No Deezer recording matched the supplied title and artist."});
    if (tied)
        return std::unexpected(Error{
            "AmbiguousTrack",
            "More than one recording matched exactly; include album or a more specific title."});
    if (auto detailed_track = details(best); detailed_track) return *detailed_track;
    return best;
}

Result<std::vector<Track>> DeezerClient::search(const std::string& query) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    auto response = get("https://api.deezer.com/search?q=" + url_encode(query) + "&limit=10");
    if (!response) return std::unexpected(response.error());
    if (query.find(" - ") == std::string::npos) {
        if (const auto artists =
                get("https://api.deezer.com/search/artist?q=" + url_encode(query) + "&limit=1");
            artists) {
            const std::regex artist_pattern(
                R"deezer(\{\s*"id"\s*:\s*([0-9]+)[\s\S]*?"name"\s*:\s*"([^"]*)")deezer");
            std::smatch artist;
            if (std::regex_search(*artists, artist, artist_pattern) &&
                normalize(artist[2].str()) == normalize(query)) {
                if (const auto top =
                        get("https://api.deezer.com/artist/" + artist[1].str() + "/top?limit=10");
                    top && top->find("\"data\":[]") == std::string::npos)
                    response = top;
            }
        }
    }
    const std::regex item_pattern(
        R"deezer(\{\s*"id"\s*:\s*([0-9]+)[\s\S]*?"title"\s*:\s*"([^"]*)"[\s\S]*?"duration"\s*:\s*([0-9]+)[\s\S]*?"artist"\s*:\s*\{[\s\S]*?"name"\s*:\s*"([^"]*)"[\s\S]*?\})deezer");
    std::sregex_iterator current(response->begin(), response->end(), item_pattern), end;
    std::vector<Track> tracks;
    for (; current != end; ++current) {
        const auto& item = *current;
        tracks.push_back(Track{.title = item[2].str(),
                               .artist = item[4].str(),
                               .provider_track_id = item[1].str(),
                               .duration_ms = std::stoll(item[3].str()) * 1000});
    }
    if (tracks.empty())
        return std::unexpected(Error{"TrackNotFound", "Deezer found no matching recordings."});
    const auto normalized_query = normalize(query);
    std::stable_sort(tracks.begin(), tracks.end(), [&](const Track& left, const Track& right) {
        const auto relevance = [&](const Track& track) {
            const auto artist = normalize(track.artist);
            const auto title = normalize(track.title);
            if (artist == normalized_query) return 3;
            if (artist.find(normalized_query) != std::string::npos) return 2;
            if (title.find(normalized_query) != std::string::npos) return 1;
            return 0;
        };
        return relevance(left) > relevance(right);
    });
    return tracks;
}

Result<std::vector<Track>> DeezerClient::chart_tracks(int limit) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    const int bounded_limit = std::clamp(limit, 1, 100);
    auto response =
        get("https://api.deezer.com/chart/0/tracks?limit=" + std::to_string(bounded_limit));
    if (!response) return std::unexpected(response.error());
    const std::regex item_pattern(
        R"deezer(\{\s*"id"\s*:\s*([0-9]+)[\s\S]*?"title"\s*:\s*"([^"]*)"[\s\S]*?"duration"\s*:\s*([0-9]+)[\s\S]*?"artist"\s*:\s*\{[\s\S]*?"name"\s*:\s*"([^"]*)"[\s\S]*?\})deezer");
    std::sregex_iterator current(response->begin(), response->end(), item_pattern), end;
    std::vector<Track> tracks;
    for (; current != end; ++current) {
        const auto& item = *current;
        tracks.push_back(Track{.title = item[2].str(),
                               .artist = item[4].str(),
                               .provider_track_id = item[1].str(),
                               .duration_ms = std::stoll(item[3].str()) * 1000});
    }
    if (tracks.empty())
        return std::unexpected(
            Error{"RecommendationSourceEmpty", "Deezer returned no chart tracks."});
    return tracks;
}

Result<Track> DeezerClient::details(const Track& track) {
    auto response = get("https://api.deezer.com/track/" + track.provider_track_id);
    if (!response) return std::unexpected(response.error());
    Track detailed = track;
    detailed.isrc = match_string(*response, "isrc");
    detailed.deezer_url = match_string(*response, "link");
    detailed.release_date = match_string(*response, "release_date");
    detailed.explicit_lyrics = match_boolean(*response, "explicit_lyrics");
    if (const auto value = match_number(*response, "duration"))
        detailed.duration_ms = *value * 1000;
    if (const auto value = match_number(*response, "track_position"))
        detailed.track_position = static_cast<int>(*value);
    if (const auto value = match_number(*response, "disk_number"))
        detailed.disk_number = static_cast<int>(*value);
    if (const auto value = match_number(*response, "rank"))
        detailed.popularity_rank = static_cast<int>(*value);
    const std::regex album_pattern(R"album("album"\s*:\s*\{[\s\S]*?"title"\s*:\s*"([^"]*)")album");
    std::smatch album;
    if (std::regex_search(*response, album, album_pattern)) detailed.album = album[1].str();
    const std::regex album_id_pattern(R"album("album"\s*:\s*\{\s*"id"\s*:\s*([0-9]+))album");
    std::smatch album_id;
    if (std::regex_search(*response, album_id, album_id_pattern)) {
        if (const auto album_response = get("https://api.deezer.com/album/" + album_id[1].str());
            album_response) {
            detailed.label = match_string(*album_response, "label");
            detailed.album_upc = match_string(*album_response, "upc");
            detailed.album_cover_url = match_string(*album_response, "cover_xl");
            detailed.release_date = match_string(*album_response, "release_date");
            if (const auto genre_id = match_number(*album_response, "genre_id");
                genre_id && *genre_id) {
                if (const auto genre_response =
                        get("https://api.deezer.com/genre/" + std::to_string(*genre_id));
                    genre_response)
                    detailed.genre = match_string(*genre_response, "name");
            }
        }
    }
    const std::regex artist_id_pattern(R"artist("artist"\s*:\s*\{\s*"id"\s*:\s*([0-9]+))artist");
    std::smatch artist_id;
    if (std::regex_search(*response, artist_id, artist_id_pattern)) {
        if (const auto artist_response = get("https://api.deezer.com/artist/" + artist_id[1].str());
            artist_response) {
            detailed.artist_picture_url = match_string(*artist_response, "picture_xl");
            if (const auto fans = match_number(*artist_response, "nb_fan"))
                detailed.artist_fan_count = static_cast<int>(*fans);
        }
    }
    return detailed;
}

Result<AudioSample> DeezerClient::resolve(const Track& track) {
    auto response = get("https://api.deezer.com/track/" + track.provider_track_id);
    if (!response) return std::unexpected(response.error());
    const auto preview = match_string(*response, "preview");
    if (!preview || preview->empty())
        return std::unexpected(
            Error{"SampleUnavailable", "Deezer did not provide a preview for this recording."});
    return AudioSample{"deezer", "audio/mpeg", *preview, 30};
}
}  // namespace musicdna
