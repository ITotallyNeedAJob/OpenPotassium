#pragma once
// Autoexec: the boot path the module runs once the engine is up.
//
// The original expands %LOCALAPPDATA%\Potassium\autoexec during the initialiser
// and runs whatever is in it before any user script. The directory layout is
// fixed and the executor depends on it: a user drops a file in, restarts, and it
// has to run -- if the loader silently skips a file the user has no way to tell
// that their script never executed.
//
// Failure policy is per file: one bad script must not stop the rest, but it must
// be reported, so the caller gets the name and the message for every failure.

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace potassium::executor {

class Registry;

struct AutoexecFailure {
    std::string file;
    std::string message;
};

struct AutoexecReport {
    std::size_t                   attempted = 0;
    std::size_t                   succeeded = 0;
    std::vector<AutoexecFailure>  failures;

    [[nodiscard]] bool clean() const noexcept { return failures.empty(); }
};

// Runs every *.luau and *.lua in the directory in name order. A missing
// directory is not an error: it is the state of a fresh install.
AutoexecReport run_autoexec(Registry& registry, const std::filesystem::path& directory);

}  // namespace potassium::executor
