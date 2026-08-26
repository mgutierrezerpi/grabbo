#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "boundary/json/json_formatter.hpp"
#include "boundary/json/taste_profile_formatter.hpp"
#include "recommendation/application/recommend_tracks.hpp"
#include "spotify/infrastructure/spotify/spotify_client.hpp"
#include "taste/application/taste_index.hpp"
#include "taste_profile/application/build_taste_profile.hpp"
#include "track_analysis/application/analyze_track_handler.hpp"

namespace {
void usage() {
    std::cerr << "Usage: musicdna analyze <song query> [--no-cache] [--verbose] [--json]\n       "
                 "musicdna analyze-file "
                 "<audio file> [--no-cache] [--verbose] [--json]\n       "
                 "musicdna console [--no-cache] [--verbose]\n       "
                 "musicdna spotify login\n       "
                 "musicdna spotify import [--output taste-profile.json]\n       "
                 "musicdna spotify sync\n       "
                 "musicdna taste build [--profile taste-profile.json] [--database taste.db] "
                 "[--limit 20]\n       "
                 "musicdna taste score <song query> [--database taste.db] [--verbose]\n       "
                 "musicdna taste context [--database taste.db]\n";
}

int analyze_interactively(const musicdna::AnalyzeOptions& options) {
    musicdna::AnalyzeTrackHandler handler;
    std::cerr
        << "MusicDNA console. Search by title or artist; type recommend for suggestions, exit, or "
           "press Ctrl-D to quit.\n";
    for (std::string query; std::cout << "song> " && std::getline(std::cin, query);) {
        if (query == "exit" || query == "quit") {
            return 0;
        }
        if (query.empty()) {
            continue;
        }
        if (query == "recommend" || query == "recommendations") {
            if (!std::filesystem::exists("taste.db")) {
                std::cerr << "Build a taste index first with bin/seed-taste.\n";
                continue;
            }
            std::cout << "What are you doing? ";
            std::string activity;
            if (!std::getline(std::cin, activity)) return 0;
            std::cout << "How are you feeling? ";
            std::string mood;
            if (!std::getline(std::cin, mood)) return 0;
            std::cout << "Finding and analyzing new chart candidates...\n";
            musicdna::RecommendTracks recommender;
            const auto recommendations = recommender.run("taste.db", activity, mood);
            if (!recommendations)
                std::cerr << musicdna::format_error_json(recommendations.error()) << '\n';
            else
                std::cout << *recommendations;
            continue;
        }
        const auto tracks = handler.search_tracks(query);
        if (!tracks) {
            std::cerr << musicdna::format_error_json(tracks.error()) << '\n';
            continue;
        }
        std::cout << "Matches:\n";
        for (std::size_t index = 0; index < tracks->size(); ++index) {
            const auto& track = tracks->at(index);
            std::cout << "  " << index + 1 << ") " << track.artist << " — " << track.title << '\n';
        }
        std::cout << "Choose a recording [1-" << tracks->size() << "] (Enter to cancel): ";
        std::string selection;
        if (!std::getline(std::cin, selection)) return 0;
        if (selection.empty()) continue;
        std::size_t choice{};
        const auto [position, error] =
            std::from_chars(selection.data(), selection.data() + selection.size(), choice);
        if (error != std::errc{} || position != selection.data() + selection.size() ||
            choice == 0 || choice > tracks->size()) {
            std::cerr << "Choose a number from the displayed options.\n";
            continue;
        }
        const auto result = handler.analyze_track(tracks->at(choice - 1), options);
        if (!result) {
            std::cerr << musicdna::format_error_json(result.error()) << '\n';
            continue;
        }
        std::cout << *result << '\n';
        if (std::filesystem::exists("taste.db")) {
            musicdna::TasteIndex taste;
            const auto score = taste.score_analysis("taste.db", *result);
            if (!score) {
                std::cerr << musicdna::format_error_json(score.error()) << '\n';
                continue;
            }
            const auto percentage = static_cast<int>(score->similarity * 100.0 + 0.5);
            std::cout << "Estimated taste match: " << percentage
                      << "% (acoustic similarity; feedback makes this more personal).\n";
            std::cout << "Like it? [y/N]: ";
            std::string liked;
            if (!std::getline(std::cin, liked)) return 0;
            if (liked == "y" || liked == "Y" || liked == "yes") {
                const auto saved = taste.record_like(
                    "taste.db",
                    tracks->at(choice - 1).artist + " - " + tracks->at(choice - 1).title, *result);
                if (!saved)
                    std::cerr << musicdna::format_error_json(saved.error()) << '\n';
                else
                    std::cout << "Added as a liked track to your taste index.\n";
            }
        }
    }
    return 0;
}
}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        usage();
        return 64;
    }
    const std::string command = argv[1];
    if (command == "taste") {
        if (argc < 3) {
            usage();
            return 64;
        }
        const std::string taste_command = argv[2];
        std::string profile = "taste-profile.json";
        std::string database = "taste.db";
        int limit = 20;
        bool verbose = false;
        std::string query;
        if (taste_command == "context") {
            if (argc == 5 && std::string(argv[3]) == "--database")
                database = argv[4];
            else if (argc != 3) {
                usage();
                return 64;
            }
        } else if (taste_command == "score") {
            if (argc < 4) {
                usage();
                return 64;
            }
            query = argv[3];
            for (int index = 4; index < argc; ++index) {
                const std::string flag = argv[index];
                if (flag == "--database" && ++index < argc)
                    database = argv[index];
                else if (flag == "--verbose")
                    verbose = true;
                else {
                    usage();
                    return 64;
                }
            }
        } else if (taste_command == "build") {
            for (int index = 3; index < argc; ++index) {
                const std::string flag = argv[index];
                if (flag == "--profile" && ++index < argc)
                    profile = argv[index];
                else if (flag == "--database" && ++index < argc)
                    database = argv[index];
                else if (flag == "--limit" && ++index < argc) {
                    const auto [position, error] = std::from_chars(
                        argv[index], argv[index] + std::string(argv[index]).size(), limit);
                    if (error != std::errc{} || *position != '\0' || limit <= 0) {
                        usage();
                        return 64;
                    }
                } else if (flag == "--verbose")
                    verbose = true;
                else {
                    usage();
                    return 64;
                }
            }
        } else {
            usage();
            return 64;
        }
        musicdna::TasteIndex index;
        if (taste_command == "context") {
            const auto result = index.context_report(database);
            if (!result) {
                std::cerr << musicdna::format_error_json(result.error()) << '\n';
                return 1;
            }
            std::cout << *result;
            return 0;
        }
        if (taste_command == "build") {
            const auto result = index.build(profile, database, limit, verbose);
            if (!result) {
                std::cerr << musicdna::format_error_json(result.error()) << '\n';
                return 1;
            }
            std::cout << "Built " << database << " with " << *result << " Track DNA vectors.\n";
            return 0;
        }
        const auto result = index.score(database, query, verbose);
        if (!result) {
            std::cerr << musicdna::format_error_json(result.error()) << '\n';
            return 1;
        }
        std::cout << *result;
        return 0;
    }
    if (command == "spotify") {
        if (argc < 3) {
            usage();
            return 64;
        }
        const std::string spotify_command = argv[2];
        musicdna::SpotifyClient spotify;
        if (spotify_command == "login") {
            if (argc != 3) {
                usage();
                return 64;
            }
            const auto logged_in = spotify.login();
            if (!logged_in) {
                std::cerr << musicdna::format_error_json(logged_in.error()) << '\n';
                return 1;
            }
            std::cout
                << "Spotify connected. Future imports refresh the local session automatically.\n";
            return 0;
        }
        if (spotify_command == "sync") {
            if (argc != 3) {
                usage();
                return 64;
            }
            const auto recent = spotify.recently_played();
            if (!recent) {
                std::cerr << musicdna::format_error_json(recent.error()) << '\n';
                return 1;
            }
            musicdna::TasteIndex index;
            const auto synced = index.sync_recent_plays("taste.db", *recent);
            if (!synced) {
                std::cerr << musicdna::format_error_json(synced.error()) << '\n';
                return 1;
            }
            std::cout << "Synced " << *synced << " new listening events.\n";
            return 0;
        }
        if (spotify_command != "import") {
            usage();
            return 64;
        }
        std::string output = "taste-profile.json";
        if (argc == 5 && std::string(argv[3]) == "--output")
            output = argv[4];
        else if (argc != 3) {
            usage();
            return 64;
        }
        musicdna::BuildTasteProfile builder;
        const auto profile = builder.run(spotify);
        if (!profile) {
            std::cerr << musicdna::format_error_json(profile.error()) << '\n';
            return 1;
        }
        std::ofstream stream(output, std::ios::trunc);
        if (!stream) {
            std::cerr << "Could not write " << output << '\n';
            return 1;
        }
        stream << musicdna::format_taste_profile_json(*profile);
        std::size_t playlist_tracks{};
        for (const auto& playlist : profile->playlists) playlist_tracks += playlist.tracks.size();
        std::cout << "Wrote " << output << " with " << profile->recently_played.size()
                  << " recent plays, " << profile->saved_tracks.size() << " saved tracks, "
                  << profile->playlists.size() << " playlists, and " << playlist_tracks
                  << " playlist tracks.\n";
        return 0;
    }
    musicdna::AnalyzeOptions options;
    const bool is_console = command == "console";
    if (!is_console && argc < 3) {
        usage();
        return 64;
    }
    const std::string subject = is_console ? "" : argv[2];
    for (int index = is_console ? 2 : 3; index < argc; ++index) {
        const std::string flag = argv[index];
        if (flag == "--no-cache")
            options.no_cache = true;
        else if (flag == "--verbose")
            options.verbose = true;
        else if (flag != "--json") {
            std::cerr << "Unknown option: " << flag << '\n';
            usage();
            return 64;
        }
    }
    if (is_console) {
        return analyze_interactively(options);
    }
    musicdna::AnalyzeTrackHandler handler;
    auto result = command == "analyze" ? handler.analyze_query(subject, options)
                  : command == "analyze-file"
                      ? handler.analyze_file(subject, options)
                      : musicdna::Result<std::string>(std::unexpected(musicdna::Error{
                            "InvalidCommand", "Use analyze, analyze-file, or console."}));
    if (!result) {
        std::cerr << musicdna::format_error_json(result.error()) << '\n';
        return 1;
    }
    std::cout << *result << '\n';
    return 0;
}
