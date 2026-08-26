#include "recommendation/application/recommend_tracks.hpp"

#include <json-c/json.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <vector>

#include "catalog/infrastructure/deezer/deezer_client.hpp"
#include "taste/application/taste_index.hpp"
#include "track_analysis/application/analyze_track_handler.hpp"

namespace musicdna {
namespace {
double number(json_object* object, const char* name) {
    json_object* value{};
    return object && json_object_object_get_ex(object, name, &value) ? json_object_get_double(value)
                                                                     : 0.0;
}

double target_bpm(const std::string& activity, const std::string& mood, int hour) {
    const std::string context = activity + " " + mood;
    if (context.find("workout") != std::string::npos ||
        context.find("party") != std::string::npos || context.find("energy") != std::string::npos ||
        context.find("energetic") != std::string::npos)
        return 132.0;
    if (context.find("sleep") != std::string::npos || context.find("calm") != std::string::npos ||
        context.find("chill") != std::string::npos || context.find("tired") != std::string::npos ||
        context.find("sad") != std::string::npos)
        return 88.0;
    if (hour >= 22 || hour < 6) return 92.0;
    if (hour < 10) return 108.0;
    return 118.0;
}

double context_bonus(const std::string& analysis, const std::string& activity,
                     const std::string& mood, int hour) {
    json_object* root = json_tokener_parse(analysis.c_str());
    if (!root) return 0.0;
    json_object *analysis_object{}, *rhythm{};
    json_object_object_get_ex(root, "analysis", &analysis_object);
    if (analysis_object) json_object_object_get_ex(analysis_object, "rhythm", &rhythm);
    const double bpm = number(rhythm, "bpm");
    json_object_put(root);
    if (bpm <= 0.0) return 0.0;
    return 0.12 * std::exp(-std::pow((bpm - target_bpm(activity, mood, hour)) / 35.0, 2.0));
}

struct Candidate {
    Track track;
    double score{};
    double acoustic_score{};
};

Result<std::vector<std::string>> discovery_queries() {
    std::ifstream file("taste-profile.json");
    if (!file)
        return std::unexpected(Error{"TasteProfileMissing", "Could not open taste-profile.json."});
    std::stringstream text;
    text << file.rdbuf();
    json_object* profile = json_tokener_parse(text.str().c_str());
    if (!profile)
        return std::unexpected(Error{"TasteProfileInvalid", "Taste profile is not valid JSON."});
    std::vector<std::string> queries;
    json_object* genres{};
    if (json_object_object_get_ex(profile, "genre_affinities", &genres)) {
        const auto count = std::min<std::size_t>(5, json_object_array_length(genres));
        for (std::size_t index = 0; index < count; ++index) {
            json_object* genre = json_object_array_get_idx(genres, index);
            json_object* name{};
            if (json_object_object_get_ex(genre, "genre", &name))
                queries.emplace_back(json_object_get_string(name));
        }
    }
    json_object* artists_by_window{};
    if (json_object_object_get_ex(profile, "top_artists", &artists_by_window)) {
        json_object* artists{};
        if (json_object_object_get_ex(artists_by_window, "long_term", &artists)) {
            const auto count = std::min<std::size_t>(5, json_object_array_length(artists));
            for (std::size_t index = 0; index < count; ++index) {
                json_object* artist = json_object_array_get_idx(artists, index);
                json_object* name{};
                if (json_object_object_get_ex(artist, "name", &name))
                    queries.emplace_back(json_object_get_string(name));
            }
        }
    }
    json_object_put(profile);
    if (queries.empty())
        return std::unexpected(
            Error{"TasteProfileInvalid", "Taste profile has no genres or artists."});
    return queries;
}

void add_known_tracks(json_object* tracks, std::set<std::string>& known) {
    if (!tracks) return;
    for (std::size_t index = 0; index < json_object_array_length(tracks); ++index) {
        json_object* track = json_object_array_get_idx(tracks, index);
        json_object *artist{}, *title{};
        if (json_object_object_get_ex(track, "artist", &artist) &&
            json_object_object_get_ex(track, "title", &title))
            known.insert(std::string(json_object_get_string(artist)) + " - " +
                         json_object_get_string(title));
    }
}

Result<std::set<std::string>> known_profile_tracks() {
    std::ifstream file("taste-profile.json");
    if (!file)
        return std::unexpected(Error{"TasteProfileMissing", "Could not open taste-profile.json."});
    std::stringstream text;
    text << file.rdbuf();
    json_object* profile = json_tokener_parse(text.str().c_str());
    if (!profile)
        return std::unexpected(Error{"TasteProfileInvalid", "Taste profile is not valid JSON."});
    std::set<std::string> known;
    json_object* tracks{};
    if (json_object_object_get_ex(profile, "recently_played", &tracks))
        add_known_tracks(tracks, known);
    if (json_object_object_get_ex(profile, "saved_tracks", &tracks))
        add_known_tracks(tracks, known);
    json_object* windows{};
    if (json_object_object_get_ex(profile, "top_tracks", &windows)) {
        json_object_object_foreach(windows, window, window_tracks) {
            static_cast<void>(window);
            add_known_tracks(window_tracks, known);
        }
    }
    json_object* playlists{};
    if (json_object_object_get_ex(profile, "playlists", &playlists)) {
        for (std::size_t index = 0; index < json_object_array_length(playlists); ++index) {
            json_object* playlist = json_object_array_get_idx(playlists, index);
            json_object* playlist_tracks{};
            if (json_object_object_get_ex(playlist, "tracks", &playlist_tracks))
                add_known_tracks(playlist_tracks, known);
        }
    }
    json_object_put(profile);
    return known;
}
}  // namespace

Result<std::string> RecommendTracks::run(const std::filesystem::path& database_path,
                                         const std::string& activity, const std::string& mood,
                                         int limit) const {
    if (limit <= 0)
        return std::unexpected(Error{"InvalidRecommendationLimit", "Limit must be positive."});
    DeezerClient catalog;
    auto queries = discovery_queries();
    if (!queries) return std::unexpected(queries.error());
    auto known_profile = known_profile_tracks();
    if (!known_profile) return std::unexpected(known_profile.error());
    std::vector<Track> discovered;
    for (const auto& query : *queries) {
        std::cerr << "Discovery query: " << query << "...\n";
        const auto results = catalog.search(query);
        if (!results) continue;
        discovered.insert(discovered.end(), results->begin(), results->end());
    }
    TasteIndex taste;
    std::vector<Track> unseen;
    std::set<std::string> deduplicated;
    for (const auto& track : discovered) {
        const std::string query = track.artist + " - " + track.title;
        if (!deduplicated.insert(query).second) continue;
        if (known_profile->contains(query)) continue;
        const auto known = taste.contains(database_path, query);
        if (!known) return std::unexpected(known.error());
        if (!*known) unseen.push_back(track);
    }
    if (unseen.empty())
        return std::unexpected(Error{"RecommendationSourceExhausted",
                                     "All current chart candidates are already indexed."});
    const auto current = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    const int hour = std::localtime(&current)->tm_hour;
    std::vector<Candidate> ranked;
    for (std::size_t start = 0; start < unseen.size(); start += 4) {
        const auto end = std::min(start + 4, unseen.size());
        std::cerr << "Recommendation analysis: candidates " << start + 1 << '-' << end << " of "
                  << unseen.size() << "...\n";
        std::vector<std::future<Result<std::string>>> workers;
        for (std::size_t index = start; index < end; ++index) {
            const Track track = unseen[index];
            workers.push_back(std::async(std::launch::async, [track] {
                AnalyzeTrackHandler analyzer;
                return analyzer.analyze_track(track, AnalyzeOptions{});
            }));
        }
        for (std::size_t index = 0; index < workers.size(); ++index) {
            auto analysis = workers[index].get();
            if (!analysis) continue;
            auto score = taste.score_analysis(database_path, *analysis);
            if (!score) continue;
            const double acoustic = score->similarity;
            ranked.push_back(Candidate{
                .track = unseen[start + index],
                .score = std::min(1.0, acoustic + context_bonus(*analysis, activity, mood, hour)),
                .acoustic_score = acoustic});
        }
    }
    if (ranked.empty())
        return std::unexpected(Error{"RecommendationUnavailable",
                                     "No current-chart candidate had an analyzable preview."});
    std::sort(ranked.begin(), ranked.end(), [](const Candidate& left, const Candidate& right) {
        return left.score > right.score;
    });
    constexpr double kMinimumRecommendationScore = 0.60;
    ranked.erase(std::remove_if(ranked.begin(), ranked.end(),
                                [](const Candidate& candidate) {
                                    return candidate.score < kMinimumRecommendationScore;
                                }),
                 ranked.end());
    std::ostringstream output;
    output << "Recommendations from genre and artist discovery queries: ";
    for (std::size_t index = 0; index < queries->size(); ++index) {
        if (index) output << ", ";
        output << queries->at(index);
    }
    output << "\n"
           << "Context: " << (activity.empty() ? "unspecified activity" : activity) << "; "
           << (mood.empty() ? "unspecified mood" : mood) << "; local hour " << hour << "\n"
           << "Songs already in your Spotify taste profile are excluded. Only candidates at 60%+ "
              "are shown; acoustic similarity remains primary.\n";
    const std::size_t count = std::min<std::size_t>(static_cast<std::size_t>(limit), ranked.size());
    if (count == 0) {
        output << "No high-confidence matches from this chart pool right now. Try again later; "
                  "the sources rotate and cached candidate analyses make future runs faster.\n";
        return output.str();
    }
    for (std::size_t index = 0; index < count; ++index) {
        const auto& candidate = ranked[index];
        output << "  " << index + 1 << ") " << candidate.track.artist << " — "
               << candidate.track.title << "  " << std::lround(candidate.score * 100.0) << "% match"
               << " (" << std::lround(candidate.acoustic_score * 100.0) << "% acoustic)\n";
    }
    if (count < static_cast<std::size_t>(limit))
        output << "Only " << count << " high-confidence match" << (count == 1 ? " was" : "es were")
               << " available from this pool.\n";
    return output.str();
}

}  // namespace musicdna
