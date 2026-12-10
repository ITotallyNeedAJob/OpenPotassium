#include "Autoexec.h"

#include <lua.h>
#include <luacode.h>
#include <lualib.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "Registry.h"

namespace potassium::executor {
namespace {

// A hard ceiling on what a single autoexec file may be. The loader reads whole
// files into memory, and a runaway script that writes to its own path would
// otherwise be able to grow without bound between restarts.
constexpr std::size_t kMaxScriptBytes = 4u * 1024u * 1024u;

bool is_script(const std::filesystem::path& path) {
    const std::string extension = path.extension().string();
    return extension == ".luau" || extension == ".lua";
}

std::string read_script(const std::filesystem::path& path, bool& ok) {
    ok = false;
    const std::uintmax_t size = std::filesystem::file_size(path);
    if (size == static_cast<std::uintmax_t>(-1) || size > kMaxScriptBytes) return {};

    std::ifstream stream(path, std::ios::binary);
    if (!stream) return {};
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    ok = stream.good() || stream.eof();
    return buffer.str();
}

bool run_one(Registry& registry, const std::filesystem::path& path, std::string& error) {
    bool read_ok = false;
    const std::string source = read_script(path, read_ok);
    if (!read_ok) {
        error = "could not read the file";
        return false;
    }

    Environment* environment = registry.create(path.filename().string(), kIdentityCoreScript);
    if (environment == nullptr) {
        error = "no environment";
        return false;
    }

    lua_State* L = environment->state;
    std::size_t size = 0;
    char* bytecode = luau_compile(source.c_str(), source.size(), nullptr, &size);
    if (bytecode == nullptr) {
        error = "compilation failed";
        return false;
    }
    const int loaded = luau_load(L, ("=" + path.filename().string()).c_str(), bytecode, size, 0);
    std::free(bytecode);
    if (loaded != 0) {
        error = lua_tostring(L, -1) != nullptr ? lua_tostring(L, -1) : "load failed";
        lua_pop(L, 1);
        return false;
    }

    if (lua_pcall(L, 0, 0, 0) != 0) {
        error = lua_tostring(L, -1) != nullptr ? lua_tostring(L, -1) : "runtime error";
        lua_pop(L, 1);
        return false;
    }
    return true;
}

}  // namespace

AutoexecReport run_autoexec(Registry& registry, const std::filesystem::path& directory) {
    AutoexecReport report;

    std::error_code code;
    if (!std::filesystem::is_directory(directory, code)) return report;

    std::vector<std::filesystem::path> scripts;
    for (const auto& entry : std::filesystem::directory_iterator(directory, code)) {
        if (code) break;
        if (!entry.is_regular_file()) continue;
        if (is_script(entry.path())) scripts.push_back(entry.path());
    }

    // Name order, so a user can prefix files to set the order. Filesystem order
    // is arbitrary and would make one boot differ from the next.
    std::sort(scripts.begin(), scripts.end(), [](const auto& left, const auto& right) {
        return left.filename().string() < right.filename().string();
    });

    for (const auto& path : scripts) {
        ++report.attempted;
        std::string error;
        if (run_one(registry, path, error)) {
            ++report.succeeded;
        } else {
            report.failures.push_back({path.filename().string(), std::move(error)});
        }
    }
    return report;
}

}  // namespace potassium::executor
