#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "shared/domain/result.hpp"
#include "spotify/domain/listening_history_provider.hpp"

namespace musicdna {

struct TasteScore {
    double similarity{};
    double nearest_distance{};
    int indexed_tracks{};
};

class TasteIndex {
   public:
    Result<int> build(const std::filesystem::path& profile_path,
                      const std::filesystem::path& database_path, int limit, bool verbose) const;
    Result<std::string> score(const std::filesystem::path& database_path, const std::string& query,
                              bool verbose) const;
    Result<TasteScore> score_analysis(const std::filesystem::path& database_path,
                                      const std::string& analysis_json) const;
    Result<bool> contains(const std::filesystem::path& database_path,
                          const std::string& query) const;
    Result<void> record_like(const std::filesystem::path& database_path, const std::string& query,
                             const std::string& analysis_json) const;
    Result<int> sync_recent_plays(const std::filesystem::path& database_path,
                                  const std::vector<SpotifyTrack>& tracks) const;
    Result<std::string> context_report(const std::filesystem::path& database_path) const;
};

}  // namespace musicdna
