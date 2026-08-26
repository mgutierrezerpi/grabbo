#include "taste/application/taste_index.hpp"

#include <json-c/json.h>
#include <sqlite3.h>
#include <sqlite-vec.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <future>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

#include "track_analysis/application/analyze_track_handler.hpp"

namespace musicdna {
namespace {
using Vector = std::vector<double>;

std::optional<std::string> string_field(json_object* object, const char* key) {
    json_object* value{};
    if (!json_object_object_get_ex(object, key, &value) ||
        !json_object_is_type(value, json_type_string))
        return std::nullopt;
    return json_object_get_string(value);
}

double number_field(json_object* object, const char* key) {
    json_object* value{};
    return json_object_object_get_ex(object, key, &value) ? json_object_get_double(value) : 0.0;
}

Vector embedding(const std::string& analysis_json) {
    json_object* root = json_tokener_parse(analysis_json.c_str());
    if (!root) return {};
    json_object* analysis{};
    if (!json_object_object_get_ex(root, "analysis", &analysis)) {
        json_object_put(root);
        return {};
    }
    json_object *rhythm{}, *tonality{}, *dynamics{}, *spectrum{}, *timbre{};
    json_object_object_get_ex(analysis, "rhythm", &rhythm);
    json_object_object_get_ex(analysis, "tonality", &tonality);
    json_object_object_get_ex(analysis, "dynamics", &dynamics);
    json_object_object_get_ex(analysis, "spectrum", &spectrum);
    json_object_object_get_ex(analysis, "timbre", &timbre);
    Vector values{number_field(rhythm, "bpm") / 250.0,
                  number_field(rhythm, "onset_rate") / 15.0,
                  (number_field(dynamics, "integrated_loudness_lufs") + 60.0) / 60.0,
                  number_field(dynamics, "rms_energy"),
                  number_field(spectrum, "spectral_centroid_hz") / 10000.0,
                  number_field(spectrum, "spectral_rolloff_hz") / 20000.0,
                  number_field(spectrum, "spectral_flux"),
                  number_field(spectrum, "spectral_entropy"),
                  number_field(spectrum, "spectral_bandwidth_hz") / 10000.0,
                  number_field(spectrum, "spectral_flatness"),
                  number_field(spectrum, "zero_crossing_rate"),
                  number_field(spectrum, "dissonance"),
                  number_field(tonality, "key_strength")};
    json_object* mfcc{};
    if (timbre && json_object_object_get_ex(timbre, "mfcc_mean", &mfcc))
        for (std::size_t index = 0; index < json_object_array_length(mfcc); ++index)
            values.push_back(json_object_get_double(json_object_array_get_idx(mfcc, index)) /
                             200.0);
    json_object_put(root);
    return values;
}

std::string serialize(const Vector& values) {
    std::ostringstream out;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index) out << ',';
        out << values[index];
    }
    return out.str();
}

Vector deserialize(const char* text) {
    Vector values;
    std::stringstream input(text ? text : "");
    for (double value; input >> value;) {
        values.push_back(value);
        input.ignore(1, ',');
    }
    return values;
}

Result<void> execute(sqlite3* database, const char* sql) {
    char* message{};
    if (sqlite3_exec(database, sql, nullptr, nullptr, &message) == SQLITE_OK) return {};
    const std::string detail = message ? message : "unknown SQLite error";
    sqlite3_free(message);
    return std::unexpected(Error{"TasteDatabaseFailure", detail});
}

Result<void> enable_sqlite_vec(sqlite3* database) {
    if (sqlite3_vec_init(database, nullptr, nullptr) == SQLITE_OK) return {};
    return std::unexpected(Error{"TasteVectorFailure", "Could not initialize sqlite-vec."});
}

void collect(json_object* array, double weight, bool rank_matters,
             std::map<std::string, double>& candidates) {
    if (!array) return;
    for (std::size_t index = 0; index < json_object_array_length(array); ++index) {
        json_object* track = json_object_array_get_idx(array, index);
        const auto title = string_field(track, "title");
        const auto artist = string_field(track, "artist");
        if (!title || !artist) continue;
        const std::string query = *artist + " - " + *title;
        const int rank = static_cast<int>(number_field(track, "rank"));
        const double rank_bonus =
            rank_matters ? 1.0 + static_cast<double>(std::clamp(51 - rank, 0, 50)) / 100.0 : 1.0;
        candidates[query] += weight * rank_bonus;
    }
}
}  // namespace

Result<int> TasteIndex::build(const std::filesystem::path& profile_path,
                              const std::filesystem::path& database_path, int limit,
                              bool verbose) const {
    std::ifstream profile_file(profile_path);
    if (!profile_file)
        return std::unexpected(Error{"TasteProfileMissing", "Could not open taste profile."});
    std::stringstream profile_text;
    profile_text << profile_file.rdbuf();
    json_object* profile = json_tokener_parse(profile_text.str().c_str());
    if (!profile)
        return std::unexpected(Error{"TasteProfileInvalid", "Taste profile is not valid JSON."});
    std::map<std::string, double> candidates;
    json_object* tracks{};
    if (json_object_object_get_ex(profile, "recently_played", &tracks))
        collect(tracks, 8.0, true, candidates);
    json_object* windows{};
    if (json_object_object_get_ex(profile, "top_tracks", &windows)) {
        json_object_object_foreach(windows, window, window_tracks) {
            const std::string_view range = window;
            const double weight = range == "short_term" ? 4.0 : range == "medium_term" ? 2.0 : 1.0;
            collect(window_tracks, weight, true, candidates);
        }
    }
    if (json_object_object_get_ex(profile, "saved_tracks", &tracks))
        collect(tracks, 0.5, false, candidates);
    json_object* playlists{};
    if (json_object_object_get_ex(profile, "playlists", &playlists)) {
        for (std::size_t index = 0; index < json_object_array_length(playlists); ++index) {
            json_object* playlist = json_object_array_get_idx(playlists, index);
            json_object* playlist_tracks{};
            if (json_object_object_get_ex(playlist, "tracks", &playlist_tracks))
                collect(playlist_tracks, 1.0, false, candidates);
        }
    }
    json_object_put(profile);
    std::vector<std::pair<std::string, double>> ranked(candidates.begin(), candidates.end());
    std::sort(ranked.begin(), ranked.end(), [](const auto& left, const auto& right) {
        return left.second == right.second ? left.first < right.first : left.second > right.second;
    });
    sqlite3* database{};
    if (sqlite3_open(database_path.c_str(), &database) != SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseFailure", "Could not open the taste database."});
    const auto vector_extension = enable_sqlite_vec(database);
    if (!vector_extension) {
        sqlite3_close(database);
        return std::unexpected(vector_extension.error());
    }
    const auto setup =
        execute(database,
                "CREATE TABLE IF NOT EXISTS taste_tracks (query TEXT PRIMARY KEY, weight REAL NOT "
                "NULL, embedding TEXT NOT NULL, analysis_json TEXT NOT NULL);"
                "CREATE VIRTUAL TABLE IF NOT EXISTS taste_vectors USING vec0(embedding float[26]);"
                "CREATE TABLE IF NOT EXISTS taste_seed_failures (query TEXT PRIMARY KEY);");
    if (!setup) {
        sqlite3_close(database);
        return std::unexpected(setup.error());
    }
    int inserted{};
    std::vector<std::pair<std::string, double>> pending;
    for (const auto& [query, weight] : ranked) {
        sqlite3_stmt* existing{};
        sqlite3_prepare_v2(database, "SELECT 1 FROM taste_tracks WHERE query = ?;", -1, &existing,
                           nullptr);
        sqlite3_bind_text(existing, 1, query.c_str(), -1, SQLITE_TRANSIENT);
        const bool indexed = sqlite3_step(existing) == SQLITE_ROW;
        sqlite3_finalize(existing);
        if (indexed) {
            sqlite3_prepare_v2(database, "UPDATE taste_tracks SET weight = ? WHERE query = ?;", -1,
                               &existing, nullptr);
            sqlite3_bind_double(existing, 1, weight);
            sqlite3_bind_text(existing, 2, query.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(existing);
            sqlite3_finalize(existing);
            continue;
        }
        sqlite3_prepare_v2(database, "SELECT 1 FROM taste_seed_failures WHERE query = ?;", -1,
                           &existing, nullptr);
        sqlite3_bind_text(existing, 1, query.c_str(), -1, SQLITE_TRANSIENT);
        const bool unavailable = sqlite3_step(existing) == SQLITE_ROW;
        sqlite3_finalize(existing);
        if (!unavailable) pending.emplace_back(query, weight);
    }
    std::cerr << "Taste seed: " << ranked.size() << " profile tracks, " << pending.size()
              << " remaining, up to " << limit << " new vectors.\n";
    if (pending.empty()) {
        sqlite3_close(database);
        return 0;
    }
    for (std::size_t start = 0; start < pending.size() && inserted < limit; start += 4) {
        std::vector<std::future<Result<std::string>>> workers;
        const auto end = std::min(start + 4, pending.size());
        std::cerr << "Analyzing tracks " << start + 1 << '-' << end << " of " << pending.size()
                  << " (" << inserted << " new vectors saved)...\n";
        for (std::size_t index = start; index < end; ++index) {
            const auto query = pending[index].first;
            workers.push_back(std::async(std::launch::async, [query, verbose] {
                AnalyzeTrackHandler analyzer;
                return analyzer.analyze_query(query, AnalyzeOptions{.verbose = verbose});
            }));
        }
        for (std::size_t offset = 0; offset < workers.size() && inserted < limit; ++offset) {
            const auto& [query, weight] = pending[start + offset];
            auto analysis = workers[offset].get();
            if (!analysis) {
                sqlite3_stmt* existing{};
                sqlite3_prepare_v2(database,
                                   "INSERT OR IGNORE INTO taste_seed_failures VALUES (?);", -1,
                                   &existing, nullptr);
                sqlite3_bind_text(existing, 1, query.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_step(existing);
                sqlite3_finalize(existing);
                continue;
            }
            const auto values = embedding(*analysis);
            if (values.empty()) continue;
            sqlite3_stmt* statement{};
            sqlite3_prepare_v2(database, "INSERT INTO taste_tracks VALUES (?, ?, ?, ?);", -1,
                               &statement, nullptr);
            sqlite3_bind_text(statement, 1, query.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(statement, 2, weight);
            const auto vector = serialize(values);
            sqlite3_bind_text(statement, 3, vector.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(statement, 4, analysis->c_str(), -1, SQLITE_TRANSIENT);
            const bool stored_track = sqlite3_step(statement) == SQLITE_DONE;
            sqlite3_finalize(statement);
            if (!stored_track) continue;
            sqlite3_int64 track_rowid{};
            sqlite3_prepare_v2(database, "SELECT rowid FROM taste_tracks WHERE query = ?;", -1,
                               &statement, nullptr);
            sqlite3_bind_text(statement, 1, query.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(statement) == SQLITE_ROW)
                track_rowid = sqlite3_column_int64(statement, 0);
            sqlite3_finalize(statement);
            if (!track_rowid) continue;
            sqlite3_prepare_v2(database,
                               "INSERT INTO taste_vectors(rowid, embedding) VALUES (?, ?);", -1,
                               &statement, nullptr);
            sqlite3_bind_int64(statement, 1, track_rowid);
            const auto vector_json = "[" + vector + "]";
            sqlite3_bind_text(statement, 2, vector_json.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(statement) == SQLITE_DONE) ++inserted;
            sqlite3_finalize(statement);
        }
    }
    sqlite3_close(database);
    if (!inserted)
        return std::unexpected(
            Error{"TasteIndexEmpty", "No remaining profile tracks could be analyzed."});
    return inserted;
}

Result<std::string> TasteIndex::score(const std::filesystem::path& database_path,
                                      const std::string& query, bool verbose) const {
    AnalyzeTrackHandler analyzer;
    auto analysis = analyzer.analyze_query(query, AnalyzeOptions{.verbose = verbose});
    if (!analysis) {
        auto matches = analyzer.search_tracks(query);
        if (!matches || matches->empty()) return std::unexpected(analysis.error());
        analysis = analyzer.analyze_track(matches->front(), AnalyzeOptions{.verbose = verbose});
        if (!analysis) return std::unexpected(analysis.error());
    }
    const auto candidate = embedding(*analysis);
    sqlite3* database{};
    if (sqlite3_open_v2(database_path.c_str(), &database, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseMissing", "Build a taste index first."});
    const auto vector_extension = enable_sqlite_vec(database);
    if (!vector_extension) {
        sqlite3_close(database);
        return std::unexpected(vector_extension.error());
    }
    sqlite3_stmt* statement{};
    sqlite3_prepare_v2(database, "SELECT embedding, weight FROM taste_tracks;", -1, &statement,
                       nullptr);
    Vector centroid;
    std::vector<std::pair<Vector, double>> profile_vectors;
    double total_weight{};
    int count{};
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto values =
            deserialize(reinterpret_cast<const char*>(sqlite3_column_text(statement, 0)));
        const double weight = sqlite3_column_double(statement, 1);
        if (centroid.empty()) centroid.resize(values.size());
        if (values.size() != centroid.size()) continue;
        for (std::size_t index = 0; index < values.size(); ++index)
            centroid[index] += values[index] * weight;
        profile_vectors.emplace_back(values, weight);
        total_weight += weight;
        ++count;
    }
    sqlite3_finalize(statement);
    sqlite3_prepare_v2(
        database,
        "SELECT distance FROM taste_vectors WHERE embedding MATCH ? ORDER BY distance LIMIT 1;", -1,
        &statement, nullptr);
    const auto candidate_json = "[" + serialize(candidate) + "]";
    sqlite3_bind_text(statement, 1, candidate_json.c_str(), -1, SQLITE_TRANSIENT);
    double nearest_distance{};
    if (sqlite3_step(statement) == SQLITE_ROW)
        nearest_distance = sqlite3_column_double(statement, 0);
    sqlite3_finalize(statement);
    sqlite3_close(database);
    if (!count || total_weight == 0.0)
        return std::unexpected(Error{"TasteIndexEmpty", "Taste index has no vectors."});
    for (auto& value : centroid) value /= total_weight;
    Vector variance(centroid.size());
    for (const auto& [values, weight] : profile_vectors)
        for (std::size_t index = 0; index < values.size(); ++index)
            variance[index] += weight * std::pow(values[index] - centroid[index], 2.0);
    for (auto& value : variance) value = std::sqrt(value / total_weight);
    double squared_distance{};
    for (std::size_t index = 0; index < candidate.size(); ++index) {
        const double scale = std::max(variance[index], 0.03);
        squared_distance += std::pow((candidate[index] - centroid[index]) / scale, 2.0);
    }
    const double standardized_distance = std::sqrt(squared_distance / candidate.size());
    std::ostringstream output;
    output << "{\n  \"query\": \"" << query << "\",\n  \"taste_similarity\": "
           << std::exp(-0.5 * standardized_distance * standardized_distance)
           << ",\n  \"indexed_tracks\": " << count
           << ",\n  \"nearest_track_distance\": " << nearest_distance
           << ",\n  \"method\": \"sqlite-vec KNN plus weighted cosine taste centroid\"\n}\n";
    return output.str();
}

Result<TasteScore> TasteIndex::score_analysis(const std::filesystem::path& database_path,
                                              const std::string& analysis_json) const {
    const auto candidate = embedding(analysis_json);
    if (candidate.empty())
        return std::unexpected(
            Error{"TasteAnalysisInvalid", "Could not derive a Track DNA vector."});
    sqlite3* database{};
    if (sqlite3_open_v2(database_path.c_str(), &database, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseMissing", "Build a taste index first."});
    const auto vector_extension = enable_sqlite_vec(database);
    if (!vector_extension) {
        sqlite3_close(database);
        return std::unexpected(vector_extension.error());
    }
    sqlite3_stmt* statement{};
    sqlite3_prepare_v2(database, "SELECT embedding, weight FROM taste_tracks;", -1, &statement,
                       nullptr);
    Vector centroid;
    std::vector<std::pair<Vector, double>> profile_vectors;
    double total_weight{};
    int count{};
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto values =
            deserialize(reinterpret_cast<const char*>(sqlite3_column_text(statement, 0)));
        const double weight = sqlite3_column_double(statement, 1);
        if (centroid.empty()) centroid.resize(values.size());
        if (values.size() != centroid.size()) continue;
        for (std::size_t index = 0; index < values.size(); ++index)
            centroid[index] += values[index] * weight;
        profile_vectors.emplace_back(values, weight);
        total_weight += weight;
        ++count;
    }
    sqlite3_finalize(statement);
    if (!count || total_weight == 0.0) {
        sqlite3_close(database);
        return std::unexpected(Error{"TasteIndexEmpty", "Taste index has no vectors."});
    }
    for (auto& value : centroid) value /= total_weight;
    Vector variance(centroid.size());
    for (const auto& [values, weight] : profile_vectors)
        for (std::size_t index = 0; index < values.size(); ++index)
            variance[index] += weight * std::pow(values[index] - centroid[index], 2.0);
    for (auto& value : variance) value = std::sqrt(value / total_weight);
    double squared_distance{};
    for (std::size_t index = 0; index < candidate.size(); ++index) {
        const double scale = std::max(variance[index], 0.03);
        squared_distance += std::pow((candidate[index] - centroid[index]) / scale, 2.0);
    }
    const double standardized_distance = std::sqrt(squared_distance / candidate.size());
    sqlite3_prepare_v2(
        database,
        "SELECT distance FROM taste_vectors WHERE embedding MATCH ? ORDER BY distance LIMIT 1;", -1,
        &statement, nullptr);
    const auto candidate_json = "[" + serialize(candidate) + "]";
    sqlite3_bind_text(statement, 1, candidate_json.c_str(), -1, SQLITE_TRANSIENT);
    double nearest_distance{};
    if (sqlite3_step(statement) == SQLITE_ROW)
        nearest_distance = sqlite3_column_double(statement, 0);
    sqlite3_finalize(statement);
    sqlite3_close(database);
    return TasteScore{.similarity = std::exp(-0.5 * standardized_distance * standardized_distance),
                      .nearest_distance = nearest_distance,
                      .indexed_tracks = count};
}

Result<bool> TasteIndex::contains(const std::filesystem::path& database_path,
                                  const std::string& query) const {
    sqlite3* database{};
    if (sqlite3_open_v2(database_path.c_str(), &database, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseMissing", "Build a taste index first."});
    sqlite3_stmt* statement{};
    if (sqlite3_prepare_v2(database, "SELECT 1 FROM taste_tracks WHERE query = ?;", -1, &statement,
                           nullptr) != SQLITE_OK) {
        sqlite3_close(database);
        return std::unexpected(Error{"TasteDatabaseFailure", "Could not read the taste index."});
    }
    sqlite3_bind_text(statement, 1, query.c_str(), -1, SQLITE_TRANSIENT);
    const bool present = sqlite3_step(statement) == SQLITE_ROW;
    sqlite3_finalize(statement);
    sqlite3_close(database);
    return present;
}

Result<void> TasteIndex::record_like(const std::filesystem::path& database_path,
                                     const std::string& query,
                                     const std::string& analysis_json) const {
    const auto values = embedding(analysis_json);
    if (values.empty())
        return std::unexpected(
            Error{"TasteAnalysisInvalid", "Could not derive a Track DNA vector."});
    sqlite3* database{};
    if (sqlite3_open(database_path.c_str(), &database) != SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseMissing", "Build a taste index first."});
    const auto vector_extension = enable_sqlite_vec(database);
    if (!vector_extension) {
        sqlite3_close(database);
        return std::unexpected(vector_extension.error());
    }
    sqlite3_stmt* statement{};
    sqlite3_prepare_v2(
        database,
        "INSERT INTO taste_tracks(query, weight, embedding, analysis_json) VALUES (?, 5, ?, ?) "
        "ON CONFLICT(query) DO UPDATE SET weight = weight + 5, embedding = excluded.embedding, "
        "analysis_json = excluded.analysis_json;",
        -1, &statement, nullptr);
    const auto vector = serialize(values);
    sqlite3_bind_text(statement, 1, query.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 2, vector.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(statement, 3, analysis_json.c_str(), -1, SQLITE_TRANSIENT);
    const bool stored = sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    if (!stored) {
        sqlite3_close(database);
        return std::unexpected(Error{"TasteDatabaseFailure", "Could not store liked track."});
    }
    sqlite3_prepare_v2(database, "SELECT rowid FROM taste_tracks WHERE query = ?;", -1, &statement,
                       nullptr);
    sqlite3_bind_text(statement, 1, query.c_str(), -1, SQLITE_TRANSIENT);
    const auto stepped = sqlite3_step(statement);
    const int row_id = stepped == SQLITE_ROW ? sqlite3_column_int(statement, 0) : 0;
    sqlite3_finalize(statement);
    sqlite3_prepare_v2(database, "DELETE FROM taste_vectors WHERE rowid = ?;", -1, &statement,
                       nullptr);
    sqlite3_bind_int(statement, 1, row_id);
    sqlite3_step(statement);
    sqlite3_finalize(statement);
    sqlite3_prepare_v2(database, "INSERT INTO taste_vectors(rowid, embedding) VALUES (?, ?);", -1,
                       &statement, nullptr);
    sqlite3_bind_int(statement, 1, row_id);
    const auto vector_json = "[" + vector + "]";
    sqlite3_bind_text(statement, 2, vector_json.c_str(), -1, SQLITE_TRANSIENT);
    const bool stored_vector = sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    sqlite3_close(database);
    if (!stored_vector)
        return std::unexpected(Error{"TasteVectorFailure", "Could not update sqlite-vec index."});
    return {};
}

Result<int> TasteIndex::sync_recent_plays(const std::filesystem::path& database_path,
                                          const std::vector<SpotifyTrack>& tracks) const {
    sqlite3* database{};
    if (sqlite3_open(database_path.c_str(), &database) != SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseMissing", "Build a taste index first."});
    const auto setup = execute(database,
                               "CREATE TABLE IF NOT EXISTS listening_events (played_at TEXT "
                               "PRIMARY KEY, spotify_id TEXT, title TEXT NOT NULL, artist TEXT NOT "
                               "NULL, utc_hour INTEGER NOT NULL, source TEXT NOT NULL);");
    if (!setup) {
        sqlite3_close(database);
        return std::unexpected(setup.error());
    }
    int inserted{};
    for (const auto& track : tracks) {
        if (!track.played_at || track.played_at->size() < 13) continue;
        sqlite3_stmt* statement{};
        sqlite3_prepare_v2(database,
                           "INSERT OR IGNORE INTO listening_events VALUES (?, ?, ?, ?, ?, ?);", -1,
                           &statement, nullptr);
        sqlite3_bind_text(statement, 1, track.played_at->c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(statement, 2, track.spotify_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(statement, 3, track.title.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(statement, 4, track.artist.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(statement, 5, std::stoi(track.played_at->substr(11, 2)));
        sqlite3_bind_text(statement, 6, "spotify_recently_played", -1, SQLITE_STATIC);
        if (sqlite3_step(statement) == SQLITE_DONE && sqlite3_changes(database) > 0) ++inserted;
        sqlite3_finalize(statement);
    }
    sqlite3_close(database);
    return inserted;
}

Result<std::string> TasteIndex::context_report(const std::filesystem::path& database_path) const {
    sqlite3* database{};
    if (sqlite3_open_v2(database_path.c_str(), &database, SQLITE_OPEN_READONLY, nullptr) !=
        SQLITE_OK)
        return std::unexpected(Error{"TasteDatabaseMissing", "Build a taste index first."});
    sqlite3_stmt* statement{};
    if (sqlite3_prepare_v2(database,
                           "SELECT utc_hour, count(*) FROM listening_events GROUP BY utc_hour "
                           "ORDER BY count(*) DESC, utc_hour;",
                           -1, &statement, nullptr) != SQLITE_OK) {
        sqlite3_close(database);
        return std::unexpected(Error{"TasteTelemetryMissing", "Run spotify sync first."});
    }
    std::ostringstream output;
    output << "{\n  \"timezone\": \"UTC\",\n  \"listening_hours\": [\n";
    bool first = true;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        if (!first) output << ",\n";
        first = false;
        output << "    {\"hour\": " << sqlite3_column_int(statement, 0)
               << ", \"plays\": " << sqlite3_column_int(statement, 1) << '}';
    }
    sqlite3_finalize(statement);
    sqlite3_close(database);
    output << "\n  ]\n}\n";
    return output.str();
}
}  // namespace musicdna
