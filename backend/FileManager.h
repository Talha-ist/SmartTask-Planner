#pragma once
#include "History.h"
#include <filesystem>
#include <string>

// Versioned local JSON storage. Load is transactional: on failure, state is unchanged.
class FileManager
{
public:
    enum class LoadResult { Loaded, Missing, Failed };
    static bool save(const std::filesystem::path& path, const AppState& state,
                     std::string& error);
    static LoadResult load(const std::filesystem::path& path, AppState& state,
                           std::string& error);
};
