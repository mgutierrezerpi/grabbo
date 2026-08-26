#pragma once

#include <filesystem>
#include <string>

#include "shared/domain/result.hpp"

namespace musicdna {

class RecommendTracks {
   public:
    Result<std::string> run(const std::filesystem::path& database_path, const std::string& activity,
                            const std::string& mood, int limit = 5) const;
};

}  // namespace musicdna
