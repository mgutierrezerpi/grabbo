#include "spotify/infrastructure/spotify/spotify_client.hpp"

#include <curl/curl.h>
#include <json-c/json.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>

#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

namespace musicdna {
namespace {
struct AccessToken {
    std::string value;
    bool is_user_token{false};
};

constexpr char kRedirectUri[] = "http://127.0.0.1:37841/callback";
constexpr char kSessionPath[] = ".cache/spotify-session.json";

std::optional<std::string> string_field(json_object* object, const char* name) {
    json_object* value{};
    if (!json_object_object_get_ex(object, name, &value) ||
        !json_object_is_type(value, json_type_string))
        return std::nullopt;
    return json_object_get_string(value);
}

size_t append_response(char* contents, size_t size, size_t count, void* user_data) {
    static_cast<std::string*>(user_data)->append(contents, size * count);
    return size * count;
}

std::string url_escape(const std::string& value) {
    CURL* curl = curl_easy_init();
    if (!curl) return "";
    char* escaped = curl_easy_escape(curl, value.c_str(), static_cast<int>(value.size()));
    const std::string result = escaped ? escaped : "";
    curl_free(escaped);
    curl_easy_cleanup(curl);
    return result;
}

std::optional<std::string> environment_value(const char* name) {
    const char* value = std::getenv(name);
    if (!value || *value == '\0') return std::nullopt;
    return value;
}

Result<std::string> request_token(const std::string& form) {
    const auto client_id = environment_value("SPOTIFY_CLIENT_ID");
    const auto client_secret = environment_value("SPOTIFY_CLIENT_SECRET");
    if (!client_id || !client_secret)
        return std::unexpected(
            Error{"SpotifyAuthRequired", "Set SPOTIFY_CLIENT_ID and SPOTIFY_CLIENT_SECRET."});
    CURL* curl = curl_easy_init();
    if (!curl)
        return std::unexpected(Error{"SpotifyFailure", "Could not initialize the HTTP client."});
    std::string body;
    const std::string credentials = *client_id + ":" + *client_secret;
    curl_easy_setopt(curl, CURLOPT_URL, "https://accounts.spotify.com/api/token");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, form.c_str());
    curl_easy_setopt(curl, CURLOPT_USERPWD, credentials.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append_response);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    const auto status = curl_easy_perform(curl);
    long http_status{};
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_easy_cleanup(curl);
    if (status != CURLE_OK || http_status >= 400)
        return std::unexpected(
            Error{"SpotifyServiceAuthFailed", "Spotify rejected the token request."});
    return body;
}

Result<std::string> refresh_token() {
    std::ifstream stream(kSessionPath);
    if (!stream)
        return std::unexpected(Error{"SpotifySessionMissing", "No local Spotify session."});
    std::stringstream contents;
    contents << stream.rdbuf();
    json_object* root = json_tokener_parse(contents.str().c_str());
    if (!root)
        return std::unexpected(Error{"SpotifySessionInvalid", "Local Spotify session is invalid."});
    const auto refresh = string_field(root, "refresh_token");
    json_object_put(root);
    if (!refresh || refresh->empty())
        return std::unexpected(
            Error{"SpotifySessionInvalid", "Local Spotify session lacks a refresh token."});
    return request_token("grant_type=refresh_token&refresh_token=" + url_escape(*refresh));
}

Result<void> write_session(const std::string& token_response) {
    json_object* root = json_tokener_parse(token_response.c_str());
    if (!root)
        return std::unexpected(Error{"SpotifyFailure", "Spotify returned invalid token JSON."});
    const auto refresh = string_field(root, "refresh_token");
    json_object_put(root);
    if (!refresh || refresh->empty())
        return std::unexpected(Error{"SpotifyFailure", "Spotify did not return a refresh token."});
    std::filesystem::create_directories(".cache");
    std::ofstream output(kSessionPath, std::ios::trunc);
    if (!output)
        return std::unexpected(
            Error{"SpotifySessionWriteFailed", "Could not save local Spotify session."});
    output << "{\"refresh_token\":\"" << *refresh << "\"}\n";
    output.close();
    chmod(kSessionPath, S_IRUSR | S_IWUSR);
    return {};
}

Result<std::string> callback_code(const std::string& expected_state) {
    const int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0)
        return std::unexpected(Error{"SpotifyCallbackFailed", "Could not create callback server."});
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(37841);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0 ||
        listen(server, 1) < 0) {
        close(server);
        return std::unexpected(Error{"SpotifyCallbackPortBusy", "Port 37841 is already in use."});
    }
    fd_set read_set;
    FD_ZERO(&read_set);
    FD_SET(server, &read_set);
    timeval timeout{.tv_sec = 300, .tv_usec = 0};
    if (select(server + 1, &read_set, nullptr, nullptr, &timeout) <= 0) {
        close(server);
        return std::unexpected(
            Error{"SpotifyCallbackTimeout", "Spotify login timed out after five minutes."});
    }
    const int client = accept(server, nullptr, nullptr);
    close(server);
    if (client < 0)
        return std::unexpected(
            Error{"SpotifyCallbackFailed", "Could not accept Spotify callback."});
    char buffer[8192]{};
    const auto received = recv(client, buffer, sizeof(buffer) - 1, 0);
    const std::string request =
        received > 0 ? std::string(buffer, static_cast<std::size_t>(received)) : "";
    const std::string response =
        "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
        "<h1>Spotify connected</h1><p>You can return to the terminal.</p>";
    send(client, response.c_str(), response.size(), 0);
    close(client);
    const auto query_start = request.find("GET /callback?");
    const auto query_end = request.find(' ', query_start);
    if (query_start == std::string::npos || query_end == std::string::npos)
        return std::unexpected(Error{"SpotifyCallbackFailed", "Spotify callback was malformed."});
    const std::string query = request.substr(query_start + 14, query_end - query_start - 14);
    const auto state_start = query.find("state=");
    const auto code_start = query.find("code=");
    if (state_start == std::string::npos || code_start == std::string::npos ||
        query.substr(state_start + 6, expected_state.size()) != expected_state)
        return std::unexpected(
            Error{"SpotifyCallbackFailed", "Spotify callback state did not match."});
    const auto code_end = query.find('&', code_start);
    CURL* curl = curl_easy_init();
    char* decoded =
        curl ? curl_easy_unescape(
                   curl, query.c_str() + code_start + 5,
                   static_cast<int>((code_end == std::string::npos ? query.size() : code_end) -
                                    code_start - 5),
                   nullptr)
             : nullptr;
    const std::string code = decoded ? decoded : "";
    curl_free(decoded);
    curl_easy_cleanup(curl);
    if (code.empty())
        return std::unexpected(
            Error{"SpotifyCallbackFailed", "Spotify returned no authorization code."});
    return code;
}

Result<AccessToken> access_token() {
    if (const char* token = std::getenv("SPOTIFY_ACCESS_TOKEN"); token && *token != '\0')
        return AccessToken{.value = token, .is_user_token = true};

    const auto refreshed = refresh_token();
    if (refreshed) {
        json_object* root = json_tokener_parse(refreshed->c_str());
        if (!root)
            return std::unexpected(
                Error{"SpotifySessionInvalid", "Spotify returned invalid refreshed-token JSON."});
        const auto token = string_field(root, "access_token");
        json_object_put(root);
        if (!token || token->empty())
            return std::unexpected(
                Error{"SpotifySessionInvalid", "Spotify returned no refreshed access token."});
        return AccessToken{.value = *token, .is_user_token = true};
    }
    if (refreshed.error().code != "SpotifySessionMissing")
        return std::unexpected(refreshed.error());

    const char* client_id = std::getenv("SPOTIFY_CLIENT_ID");
    const char* client_secret = std::getenv("SPOTIFY_CLIENT_SECRET");
    if (!client_id || *client_id == '\0' || !client_secret || *client_secret == '\0')
        return std::unexpected(
            Error{"SpotifyAuthRequired",
                  "Set SPOTIFY_ACCESS_TOKEN, or SPOTIFY_CLIENT_ID and SPOTIFY_CLIENT_SECRET for "
                  "automatic client-credentials authentication."});

    CURL* curl = curl_easy_init();
    if (!curl)
        return std::unexpected(Error{"SpotifyFailure", "Could not initialize the HTTP client."});
    std::string body;
    const std::string credentials = std::string(client_id) + ":" + client_secret;
    curl_easy_setopt(curl, CURLOPT_URL, "https://accounts.spotify.com/api/token");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, "grant_type=client_credentials");
    curl_easy_setopt(curl, CURLOPT_USERPWD, credentials.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append_response);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    const auto status = curl_easy_perform(curl);
    long http_status{};
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_easy_cleanup(curl);
    if (status != CURLE_OK || http_status >= 400)
        return std::unexpected(Error{"SpotifyServiceAuthFailed",
                                     "Spotify rejected the configured client credentials."});
    json_object* root = json_tokener_parse(body.c_str());
    if (!root)
        return std::unexpected(
            Error{"SpotifyServiceAuthFailed", "Spotify returned invalid token JSON."});
    const auto token = string_field(root, "access_token");
    json_object_put(root);
    if (!token || token->empty())
        return std::unexpected(
            Error{"SpotifyServiceAuthFailed", "Spotify did not return an access token."});
    return AccessToken{.value = *token};
}

Result<std::string> get(const std::string& path) {
    auto token = access_token();
    if (!token) return std::unexpected(token.error());
    CURL* curl = curl_easy_init();
    if (!curl)
        return std::unexpected(Error{"SpotifyFailure", "Could not initialize the HTTP client."});
    std::string body;
    struct curl_slist* headers = nullptr;
    const std::string authorization = "Authorization: Bearer " + token->value;
    headers = curl_slist_append(headers, authorization.c_str());
    curl_easy_setopt(curl, CURLOPT_URL, ("https://api.spotify.com/v1" + path).c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, append_response);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    const auto status = curl_easy_perform(curl);
    long http_status{};
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if (status != CURLE_OK)
        return std::unexpected(Error{"SpotifyFailure", "Spotify request failed."});
    if (http_status == 401 || http_status == 403) {
        if (!token->is_user_token)
            return std::unexpected(Error{
                "SpotifyUserAuthorizationRequired",
                "Client credentials authenticate Grabbo, not a Spotify account. Spotify does not "
                "allow them to read your listening history or top tracks."});
        return std::unexpected(Error{
            "SpotifyFailure", "Spotify rejected the user access token or its required scopes."});
    }
    if (http_status >= 400)
        return std::unexpected(Error{"SpotifyFailure", "Spotify request failed."});
    return body;
}
SpotifyTrack parse_track(json_object* object, int rank, const std::string& source) {
    SpotifyTrack track;
    track.spotify_id = string_field(object, "id").value_or("");
    track.title = string_field(object, "name").value_or("Unknown track");
    track.rank = rank;
    track.source = source;
    json_object* artists{};
    if (json_object_object_get_ex(object, "artists", &artists) &&
        json_object_array_length(artists) > 0)
        track.artist =
            string_field(json_object_array_get_idx(artists, 0), "name").value_or("Unknown artist");
    json_object* album{};
    if (json_object_object_get_ex(object, "album", &album))
        track.album = string_field(album, "name");
    json_object* external_ids{};
    if (json_object_object_get_ex(object, "external_ids", &external_ids))
        track.isrc = string_field(external_ids, "isrc");
    json_object* urls{};
    if (json_object_object_get_ex(object, "external_urls", &urls))
        track.spotify_url = string_field(urls, "spotify");
    return track;
}
Result<json_object*> document(const std::string& path) {
    auto response = get(path);
    if (!response) return std::unexpected(response.error());
    json_object* root = json_tokener_parse(response->c_str());
    if (!root) return std::unexpected(Error{"SpotifyFailure", "Spotify returned invalid JSON."});
    return root;
}
}  // namespace

Result<void> SpotifyClient::login() {
    const auto client_id = environment_value("SPOTIFY_CLIENT_ID");
    if (!client_id)
        return std::unexpected(
            Error{"SpotifyAuthRequired", "Set SPOTIFY_CLIENT_ID and SPOTIFY_CLIENT_SECRET."});
    std::ifstream entropy("/dev/urandom", std::ios::binary);
    unsigned char bytes[24]{};
    entropy.read(reinterpret_cast<char*>(bytes), sizeof(bytes));
    if (!entropy)
        return std::unexpected(Error{"SpotifyLoginFailed", "Could not create secure login state."});
    static constexpr char hex[] = "0123456789abcdef";
    std::string state;
    state.reserve(sizeof(bytes) * 2);
    for (const auto byte : bytes) {
        state.push_back(hex[byte >> 4]);
        state.push_back(hex[byte & 0x0f]);
    }
    const std::string url =
        "https://accounts.spotify.com/authorize?client_id=" + url_escape(*client_id) +
        "&response_type=code&redirect_uri=" + url_escape(kRedirectUri) + "&scope=" +
        url_escape(
            "user-read-recently-played user-top-read user-library-read "
            "playlist-read-private playlist-read-collaborative") +
        "&state=" + state;
    const auto child = fork();
    if (child == 0) {
        execlp("open", "open", url.c_str(), nullptr);
        _exit(127);
    }
    if (child < 0)
        return std::unexpected(
            Error{"SpotifyLoginFailed", "Could not open the Spotify login page."});
    const auto code = callback_code(state);
    if (!code) return std::unexpected(code.error());
    const auto token = request_token("grant_type=authorization_code&code=" + url_escape(*code) +
                                     "&redirect_uri=" + url_escape(kRedirectUri));
    if (!token) return std::unexpected(token.error());
    return write_session(*token);
}

Result<std::vector<SpotifyTrack>> SpotifyClient::recently_played() {
    auto root = document("/me/player/recently-played?limit=50");
    if (!root) return std::unexpected(root.error());
    std::vector<SpotifyTrack> tracks;
    json_object* items{};
    if (json_object_object_get_ex(*root, "items", &items)) {
        for (std::size_t index = 0; index < json_object_array_length(items); ++index) {
            json_object* item = json_object_array_get_idx(items, index);
            json_object* track{};
            if (!json_object_object_get_ex(item, "track", &track)) continue;
            auto parsed = parse_track(track, static_cast<int>(index + 1), "recently_played");
            parsed.played_at = string_field(item, "played_at");
            tracks.push_back(std::move(parsed));
        }
    }
    json_object_put(*root);
    return tracks;
}

Result<std::vector<SpotifyTrack>> SpotifyClient::saved_tracks() {
    std::vector<SpotifyTrack> tracks;
    for (int offset = 0;; offset += 50) {
        std::cerr << "  Saved tracks " << offset + 1 << '-' << offset + 50 << "...\n";
        auto root = document("/me/tracks?limit=50&offset=" + std::to_string(offset));
        if (!root) return std::unexpected(root.error());
        json_object* items{};
        const std::size_t item_count =
            json_object_object_get_ex(*root, "items", &items) ? json_object_array_length(items) : 0;
        for (std::size_t index = 0; index < item_count; ++index) {
            json_object* item = json_object_array_get_idx(items, index);
            json_object* track{};
            if (!json_object_object_get_ex(item, "track", &track)) continue;
            auto parsed = parse_track(track, static_cast<int>(tracks.size() + 1), "saved_tracks");
            parsed.played_at = string_field(item, "added_at");
            tracks.push_back(std::move(parsed));
        }
        json_object_put(*root);
        if (item_count < 50) break;
    }
    return tracks;
}

Result<std::vector<SpotifyPlaylist>> SpotifyClient::playlists() {
    std::vector<SpotifyPlaylist> playlists;
    for (int offset = 0;; offset += 50) {
        std::cerr << "  Playlist list " << offset + 1 << '-' << offset + 50 << "...\n";
        auto root = document("/me/playlists?limit=50&offset=" + std::to_string(offset));
        if (!root) return std::unexpected(root.error());
        json_object* items{};
        const std::size_t playlist_count =
            json_object_object_get_ex(*root, "items", &items) ? json_object_array_length(items) : 0;
        for (std::size_t playlist_index = 0; playlist_index < playlist_count; ++playlist_index) {
            json_object* playlist = json_object_array_get_idx(items, playlist_index);
            const auto id = string_field(playlist, "id");
            if (!id || id->empty()) continue;
            SpotifyPlaylist imported{
                .spotify_id = *id,
                .name = string_field(playlist, "name").value_or("Untitled playlist")};
            std::cerr << "  Playlist " << playlists.size() + 1 << ": " << imported.name << "...\n";
            for (int track_offset = 0;; track_offset += 100) {
                std::cerr << "    Tracks " << track_offset + 1 << '-' << track_offset + 100
                          << "...\n";
                auto playlist_root =
                    document("/playlists/" + url_escape(*id) +
                             "/items?limit=100&offset=" + std::to_string(track_offset));
                if (!playlist_root) {
                    json_object_put(*root);
                    return std::unexpected(playlist_root.error());
                }
                json_object* track_items{};
                const std::size_t track_count =
                    json_object_object_get_ex(*playlist_root, "items", &track_items)
                        ? json_object_array_length(track_items)
                        : 0;
                for (std::size_t track_index = 0; track_index < track_count; ++track_index) {
                    json_object* item = json_object_array_get_idx(track_items, track_index);
                    json_object* track{};
                    if (!json_object_object_get_ex(item, "track", &track) || !track) continue;
                    imported.tracks.push_back(
                        parse_track(track, static_cast<int>(imported.tracks.size() + 1),
                                    "playlist:" + imported.name));
                }
                json_object_put(*playlist_root);
                if (track_count < 100) break;
            }
            playlists.push_back(std::move(imported));
        }
        json_object_put(*root);
        if (playlist_count < 50) break;
    }
    return playlists;
}

Result<std::vector<SpotifyTrack>> SpotifyClient::top_tracks(const std::string& time_range) {
    auto root = document("/me/top/tracks?limit=50&time_range=" + time_range);
    if (!root) return std::unexpected(root.error());
    std::vector<SpotifyTrack> tracks;
    json_object* items{};
    if (json_object_object_get_ex(*root, "items", &items))
        for (std::size_t index = 0; index < json_object_array_length(items); ++index)
            tracks.push_back(parse_track(json_object_array_get_idx(items, index),
                                         static_cast<int>(index + 1), time_range));
    json_object_put(*root);
    return tracks;
}

Result<std::vector<SpotifyArtist>> SpotifyClient::top_artists(const std::string& time_range) {
    auto root = document("/me/top/artists?limit=50&time_range=" + time_range);
    if (!root) return std::unexpected(root.error());
    std::vector<SpotifyArtist> artists;
    json_object* items{};
    if (json_object_object_get_ex(*root, "items", &items)) {
        for (std::size_t index = 0; index < json_object_array_length(items); ++index) {
            json_object* item = json_object_array_get_idx(items, index);
            SpotifyArtist artist{.spotify_id = string_field(item, "id").value_or(""),
                                 .name = string_field(item, "name").value_or("Unknown artist"),
                                 .rank = static_cast<int>(index + 1),
                                 .source = time_range};
            json_object* genres{};
            if (json_object_object_get_ex(item, "genres", &genres))
                for (std::size_t genre = 0; genre < json_object_array_length(genres); ++genre)
                    artist.genres.emplace_back(
                        json_object_get_string(json_object_array_get_idx(genres, genre)));
            artists.push_back(std::move(artist));
        }
    }
    json_object_put(*root);
    return artists;
}
}  // namespace musicdna
