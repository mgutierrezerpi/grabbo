#include "taste_profile/application/build_taste_profile.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

namespace musicdna {
Result<TasteProfile> BuildTasteProfile::run(ListeningHistoryProvider& provider) const {
    TasteProfile profile;
    const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::ostringstream timestamp;
    timestamp << std::put_time(std::gmtime(&now), "%FT%TZ");
    profile.generated_at = timestamp.str();
    profile.limitations =
        "recently_played is Spotify's most recent 50 plays; saved_tracks is a complete library "
        "snapshot, not listening history; playlists are currently owned and followed playlists; "
        "top windows are Spotify-defined, not calendar-year history.";
    std::cerr << "Spotify import: fetching recent plays...\n";
    auto recent = provider.recently_played();
    if (!recent) return std::unexpected(recent.error());
    profile.recently_played = std::move(*recent);
    std::cerr << "Spotify import: fetching saved tracks...\n";
    auto saved_tracks = provider.saved_tracks();
    if (!saved_tracks) return std::unexpected(saved_tracks.error());
    profile.saved_tracks = std::move(*saved_tracks);
    std::cerr << "Spotify import: fetching playlists and their tracks...\n";
    auto playlists = provider.playlists();
    if (!playlists) return std::unexpected(playlists.error());
    profile.playlists = std::move(*playlists);
    std::map<std::string, int> genres;
    for (const std::string window : {"short_term", "medium_term", "long_term"}) {
        std::cerr << "Spotify import: fetching " << window << " top tracks and artists...\n";
        auto tracks = provider.top_tracks(window);
        if (!tracks) return std::unexpected(tracks.error());
        profile.top_tracks.emplace(window, std::move(*tracks));
        auto artists = provider.top_artists(window);
        if (!artists) return std::unexpected(artists.error());
        for (const auto& artist : *artists)
            for (const auto& genre : artist.genres) ++genres[genre];
        profile.top_artists.emplace(window, std::move(*artists));
    }
    for (const auto& [genre, score] : genres) profile.genre_affinities.emplace_back(genre, score);
    std::sort(profile.genre_affinities.begin(), profile.genre_affinities.end(),
              [](const auto& left, const auto& right) { return left.second > right.second; });
    return profile;
}
}  // namespace musicdna
