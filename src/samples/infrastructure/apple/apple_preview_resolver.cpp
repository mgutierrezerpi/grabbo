#include "samples/infrastructure/apple/apple_preview_resolver.hpp"
#include <curl/curl.h>
#include <json-c/json.h>

#include <algorithm>
#include <regex>
namespace musicdna {
namespace {
size_t append(char* data, size_t size, size_t count, void* out) {
    static_cast<std::string*>(out)->append(data, size * count);
    return size * count;
}
std::string encode(CURL* curl, const std::string& text) {
    char* value = curl_easy_escape(curl, text.c_str(), static_cast<int>(text.size()));
    std::string result = value ? value : "";
    curl_free(value);
    return result;
}
}  // namespace
Result<AudioSample> ApplePreviewResolver::resolve(const Track& track) const {
    CURL* curl = curl_easy_init();
    if (!curl)
        return std::unexpected(Error{"AppleFailure", "Could not initialize Apple preview search."});
    std::string body;
    const auto term = encode(curl, track.artist + " " + track.title);
    curl_easy_setopt(
        curl, CURLOPT_URL,
        ("https://itunes.apple.com/search?media=music&entity=song&limit=10&term=" + term).c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
    const auto status = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    std::regex preview("\\\"previewUrl\\\":\\\"([^\\\"]+)\\\"");
    std::smatch match;
    if (status != CURLE_OK || !std::regex_search(body, match, preview))
        return std::unexpected(
            Error{"SampleUnavailable", "Neither Deezer nor Apple provided a preview."});
    return AudioSample{"apple-itunes", "audio/mpeg", match[1].str(), 30};
}

Result<std::vector<Track>> ApplePreviewResolver::uruguay_chart_tracks(int limit) const {
    CURL* curl = curl_easy_init();
    if (!curl)
        return std::unexpected(
            Error{"AppleFailure", "Could not initialize Uruguay chart request."});
    std::string body;
    const int bounded_limit = std::clamp(limit, 1, 100);
    const std::string url = "https://rss.applemarketingtools.com/api/v2/uy/music/most-played/" +
                            std::to_string(bounded_limit) + "/songs.json";
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
    const auto status = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if (status != CURLE_OK)
        return std::unexpected(Error{"AppleFailure", "Could not fetch the Uruguay chart."});
    std::vector<Track> tracks;
    json_object* root = json_tokener_parse(body.c_str());
    json_object *feed{}, *results{};
    if (root && json_object_object_get_ex(root, "feed", &feed) &&
        json_object_object_get_ex(feed, "results", &results)) {
        for (std::size_t index = 0; index < json_object_array_length(results); ++index) {
            json_object* item = json_object_array_get_idx(results, index);
            json_object *artist{}, *id{}, *name{};
            if (!json_object_object_get_ex(item, "artistName", &artist) ||
                !json_object_object_get_ex(item, "id", &id) ||
                !json_object_object_get_ex(item, "name", &name))
                continue;
            tracks.push_back(
                Track{.title = json_object_get_string(name),
                      .artist = json_object_get_string(artist),
                      .provider_track_id = "apple:" + std::string(json_object_get_string(id))});
        }
    }
    if (root) json_object_put(root);
    if (tracks.empty())
        return std::unexpected(
            Error{"RecommendationSourceEmpty", "Apple's Uruguay chart returned no songs."});
    return tracks;
}
}  // namespace musicdna
