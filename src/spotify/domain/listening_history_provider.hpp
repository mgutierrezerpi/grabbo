#pragma once

#include <optional>
#include <string>
#include <vector>

#include "shared/domain/result.hpp"

namespace musicdna {

struct SpotifyTrack {
    std::string spotify_id;
    std::string title;
    std::string artist;
    std::optional<std::string> album;
    std::optional<std::string> isrc;
    std::optional<std::string> spotify_url;
    std::optional<std::string> played_at;
    int rank{};
    std::string source;
};

struct SpotifyArtist {
    std::string spotify_id;
    std::string name;
    std::vector<std::string> genres;
    int rank{};
    std::string source;
};

struct SpotifyPlaylist {
    std::string spotify_id;
    std::string name;
    std::vector<SpotifyTrack> tracks;
};

class ListeningHistoryProvider {
   public:
    virtual ~ListeningHistoryProvider() = default;
    virtual Result<std::vector<SpotifyTrack>> recently_played() = 0;
    virtual Result<std::vector<SpotifyTrack>> saved_tracks() = 0;
    virtual Result<std::vector<SpotifyPlaylist>> playlists() = 0;
    virtual Result<std::vector<SpotifyTrack>> top_tracks(const std::string& time_range) = 0;
    virtual Result<std::vector<SpotifyArtist>> top_artists(const std::string& time_range) = 0;
};

}  // namespace musicdna
