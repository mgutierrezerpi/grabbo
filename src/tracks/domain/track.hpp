#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace musicdna {

struct Track {
    std::string title;
    std::string artist;
    std::optional<std::string> album;
    std::optional<std::string> isrc;
    std::string provider_track_id;
    std::optional<std::int64_t> duration_ms;
    std::optional<std::string> genre;
    std::optional<std::string> release_date;
    std::optional<std::string> label;
    std::optional<std::string> deezer_url;
    std::optional<std::string> album_upc;
    std::optional<int> track_position;
    std::optional<int> disk_number;
    std::optional<int> popularity_rank;
    std::optional<bool> explicit_lyrics;
    std::optional<int> artist_fan_count;
    std::optional<std::string> artist_picture_url;
    std::optional<std::string> album_cover_url;
};

}  // namespace musicdna
