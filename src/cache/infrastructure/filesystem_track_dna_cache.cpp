#include "cache/infrastructure/filesystem_track_dna_cache.hpp"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace musicdna {
FilesystemTrackDnaCache::FilesystemTrackDnaCache(std::filesystem::path root)
    : root_(std::move(root)) {}

Result<std::string> FilesystemTrackDnaCache::read(const std::string& key) {
    const auto file = root_ / key / "analysis.json";
    std::ifstream stream(file);
    if (!stream) return std::unexpected(Error{"CacheMiss", "No cached analysis exists."});
    return std::string(std::istreambuf_iterator<char>(stream), {});
}

Result<bool> FilesystemTrackDnaCache::write(const std::string& key, const std::string& json) {
    std::error_code error;
    const auto directory = root_ / key;
    std::filesystem::create_directories(directory, error);
    if (error)
        return std::unexpected(Error{"CacheFailure", "Could not create the cache directory."});
    std::ofstream stream(directory / "analysis.json", std::ios::trunc);
    if (!stream) return std::unexpected(Error{"CacheFailure", "Could not write the cache entry."});
    stream << json;
    return true;
}

std::filesystem::path default_cache_directory() {
    if (const char* xdg = std::getenv("XDG_CACHE_HOME"); xdg != nullptr && *xdg != '\0')
        return std::filesystem::path(xdg) / "musicdna";
    if (const char* home = std::getenv("HOME"); home != nullptr && *home != '\0')
        return std::filesystem::path(home) / ".cache" / "musicdna";
    return std::filesystem::temp_directory_path() / "musicdna-cache";
}

std::string cache_key_for(const std::string& identity) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const char character : identity) {
        hash ^= static_cast<unsigned char>(character);
        hash *= 1099511628211ULL;
    }
    std::ostringstream result;
    result << std::hex << std::setfill('0') << std::setw(16) << hash;
    return result.str();
}
}  // namespace musicdna
