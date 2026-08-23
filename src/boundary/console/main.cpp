#include <charconv>
#include <iostream>
#include <string>
#include <vector>

#include "boundary/json/json_formatter.hpp"
#include "track_analysis/application/analyze_track_handler.hpp"

namespace {
void usage() {
    std::cerr << "Usage: musicdna analyze <song query> [--no-cache] [--verbose] [--json]\n       "
                 "musicdna analyze-file "
                 "<audio file> [--no-cache] [--verbose] [--json]\n       "
                 "musicdna console [--no-cache] [--verbose]\n";
}

int analyze_interactively(const musicdna::AnalyzeOptions& options) {
    musicdna::AnalyzeTrackHandler handler;
    std::cerr
        << "MusicDNA console. Search by title or artist; type exit or press Ctrl-D to quit.\n";
    for (std::string query; std::cout << "song> " && std::getline(std::cin, query);) {
        if (query == "exit" || query == "quit") {
            return 0;
        }
        if (query.empty()) {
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
