#pragma once

#include <filesystem>
#include <string>

#include "shared/domain/result.hpp"
#include "tracks/domain/track.hpp"

namespace musicdna {

struct AnalyzeOptions {
    bool no_cache{false};
    bool verbose{false};
};

class AnalyzeTrackHandler {
   public:
    Result<std::vector<Track>> search_tracks(const std::string& query) const;
    Result<std::string> analyze_track(const Track& track, const AnalyzeOptions& options) const;
    Result<std::string> analyze_query(const std::string& query,
                                      const AnalyzeOptions& options) const;
    Result<std::string> analyze_file(const std::filesystem::path& file,
                                     const AnalyzeOptions& options) const;
};

}  // namespace musicdna
