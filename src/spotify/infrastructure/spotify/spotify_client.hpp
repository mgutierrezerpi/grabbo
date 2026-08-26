#pragma once

#include "spotify/domain/listening_history_provider.hpp"

namespace musicdna {

class SpotifyClient final : public ListeningHistoryProvider {
   public:
    Result<void> login();
    Result<std::vector<SpotifyTrack>> recently_played() override;
    Result<std::vector<SpotifyTrack>> saved_tracks() override;
    Result<std::vector<SpotifyPlaylist>> playlists() override;
    Result<std::vector<SpotifyTrack>> top_tracks(const std::string& time_range) override;
    Result<std::vector<SpotifyArtist>> top_artists(const std::string& time_range) override;
};

}  // namespace musicdna
