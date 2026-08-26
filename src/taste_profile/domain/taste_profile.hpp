#pragma once

#include <map>
#include <string>
#include <vector>

#include "spotify/domain/listening_history_provider.hpp"

namespace musicdna {

struct TasteProfile {
    int schema_version{1};
    std::string generated_at;
    std::string provider{"spotify"};
    std::string limitations;
    std::vector<SpotifyTrack> recently_played;
    std::vector<SpotifyTrack> saved_tracks;
    std::vector<SpotifyPlaylist> playlists;
    std::map<std::string, std::vector<SpotifyTrack>> top_tracks;
    std::map<std::string, std::vector<SpotifyArtist>> top_artists;
    std::vector<std::pair<std::string, int>> genre_affinities;
};

}  // namespace musicdna
