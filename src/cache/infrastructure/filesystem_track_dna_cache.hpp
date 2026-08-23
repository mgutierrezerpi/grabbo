#pragma once

#include <filesystem>

#include "cache/domain/track_dna_cache.hpp"

namespace musicdna {

class FilesystemTrackDnaCache final : public TrackDnaCache {
   public:
    explicit FilesystemTrackDnaCache(std::filesystem::path root);
    Result<std::string> read(const std::string& key) override;
    Result<bool> write(const std::string& key, const std::string& json) override;

   private:
    std::filesystem::path root_;
};

std::filesystem::path default_cache_directory();
std::string cache_key_for(const std::string& identity);

}  // namespace musicdna
