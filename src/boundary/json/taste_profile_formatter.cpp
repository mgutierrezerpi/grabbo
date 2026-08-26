#include "boundary/json/taste_profile_formatter.hpp"

#include <sstream>

namespace musicdna {
namespace {
std::string escape(const std::string& text) {
    std::string value;
    for (const char character : text) {
        switch (character) {
            case '"':
                value += "\\\"";
                break;
            case '\\':
                value += "\\\\";
                break;
            case '\n':
                value += "\\n";
                break;
            case '\r':
                value += "\\r";
                break;
            case '\t':
                value += "\\t";
                break;
            default:
                value += character;
        }
    }
    return value;
}

std::string indent(int level) { return std::string(static_cast<std::size_t>(level * 2), ' '); }

void optional_string(std::ostringstream& out, const std::optional<std::string>& value) {
    if (value)
        out << '"' << escape(*value) << '"';
    else
        out << "null";
}

void track(std::ostringstream& out, const SpotifyTrack& value, int level) {
    const auto pad = indent(level);
    out << pad << "{\n";
    out << pad << "  \"spotify_id\": \"" << escape(value.spotify_id) << "\",\n";
    out << pad << "  \"title\": \"" << escape(value.title) << "\",\n";
    out << pad << "  \"artist\": \"" << escape(value.artist) << "\",\n";
    out << pad << "  \"album\": ";
    optional_string(out, value.album);
    out << ",\n" << pad << "  \"isrc\": ";
    optional_string(out, value.isrc);
    out << ",\n" << pad << "  \"spotify_url\": ";
    optional_string(out, value.spotify_url);
    out << ",\n" << pad << "  \"observed_at\": ";
    optional_string(out, value.played_at);
    out << ",\n" << pad << "  \"rank\": " << value.rank << ",\n";
    out << pad << "  \"source\": \"" << escape(value.source) << "\"\n" << pad << '}';
}

void tracks(std::ostringstream& out, const std::vector<SpotifyTrack>& values, int level) {
    out << "[\n";
    for (std::size_t index = 0; index < values.size(); ++index) {
        track(out, values[index], level + 1);
        out << (index + 1 == values.size() ? "\n" : ",\n");
    }
    out << indent(level) << ']';
}

void artists(std::ostringstream& out, const std::vector<SpotifyArtist>& values, int level) {
    out << "[\n";
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto& artist = values[index];
        const auto pad = indent(level + 1);
        out << pad << "{\n"
            << pad << "  \"spotify_id\": \"" << escape(artist.spotify_id) << "\",\n"
            << pad << "  \"name\": \"" << escape(artist.name) << "\",\n"
            << pad << "  \"rank\": " << artist.rank << ",\n"
            << pad << "  \"source\": \"" << escape(artist.source) << "\",\n"
            << pad << "  \"genres\": [";
        for (std::size_t genre = 0; genre < artist.genres.size(); ++genre) {
            if (genre) out << ", ";
            out << '"' << escape(artist.genres[genre]) << '"';
        }
        out << "]\n" << pad << '}' << (index + 1 == values.size() ? "\n" : ",\n");
    }
    out << indent(level) << ']';
}

void playlists(std::ostringstream& out, const std::vector<SpotifyPlaylist>& values, int level) {
    out << "[\n";
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto& playlist = values[index];
        const auto pad = indent(level + 1);
        out << pad << "{\n"
            << pad << "  \"spotify_id\": \"" << escape(playlist.spotify_id) << "\",\n"
            << pad << "  \"name\": \"" << escape(playlist.name) << "\",\n"
            << pad << "  \"tracks\": ";
        tracks(out, playlist.tracks, level + 1);
        out << "\n" << pad << '}' << (index + 1 == values.size() ? "\n" : ",\n");
    }
    out << indent(level) << ']';
}
}  // namespace

std::string format_taste_profile_json(const TasteProfile& profile) {
    std::ostringstream out;
    out << "{\n  \"schema_version\": " << profile.schema_version << ",\n";
    out << "  \"generated_at\": \"" << escape(profile.generated_at) << "\",\n";
    out << "  \"provider\": \"" << escape(profile.provider) << "\",\n";
    out << "  \"limitations\": \"" << escape(profile.limitations) << "\",\n";
    out << "  \"genre_affinities\": [\n";
    for (std::size_t index = 0; index < profile.genre_affinities.size(); ++index) {
        const auto& [genre, occurrences] = profile.genre_affinities[index];
        out << "    {\"genre\": \"" << escape(genre)
            << "\", \"artist_occurrences\": " << occurrences << "}"
            << (index + 1 == profile.genre_affinities.size() ? "\n" : ",\n");
    }
    out << "  ],\n  \"recently_played\": ";
    tracks(out, profile.recently_played, 1);
    out << ",\n  \"saved_tracks\": ";
    tracks(out, profile.saved_tracks, 1);
    out << ",\n  \"playlists\": ";
    playlists(out, profile.playlists, 1);
    out << ",\n  \"top_tracks\": {\n";
    for (auto it = profile.top_tracks.begin(); it != profile.top_tracks.end(); ++it) {
        out << "    \"" << escape(it->first) << "\": ";
        tracks(out, it->second, 2);
        out << (std::next(it) == profile.top_tracks.end() ? "\n" : ",\n");
    }
    out << "  },\n  \"top_artists\": {\n";
    for (auto it = profile.top_artists.begin(); it != profile.top_artists.end(); ++it) {
        out << "    \"" << escape(it->first) << "\": ";
        artists(out, it->second, 2);
        out << (std::next(it) == profile.top_artists.end() ? "\n" : ",\n");
    }
    out << "  }\n}\n";
    return out.str();
}
}  // namespace musicdna
