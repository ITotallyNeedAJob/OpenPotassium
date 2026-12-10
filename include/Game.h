#pragma once
// Instance walk.
//
// The engine's half of an executor is reading the game's object graph: names,
// children, class descriptors. That graph is the client's memory, laid out by
// whatever struct definitions the current build uses, so every field access goes
// through one offsets block. Offsets change with the client; the walk does not.
//
// The walk is deliberately separate from discovery. Discovery (finding the
// DataModel pointer in the first place) is a client-specific scan and lives
// behind Offsets::data_model, which is zero until it is filled from a build.
// Everything below is testable against a synthetic graph, and is tested that way.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace potassium::game {

// Field offsets inside one client Instance, in bytes from the instance pointer.
// Every value is FILL: they are properties of the client binary, not of this
// reconstruction, and a wrong one is a read of unrelated memory, which is why
// the accessors validate before dereferencing.
struct Offsets {
    std::uint32_t name = 0;              // FILL: const char* holding the instance name
    std::uint32_t children_begin = 0;    // FILL: pointer to the first child slot
    std::uint32_t children_end = 0;      // FILL: one past the last child slot
    std::uint32_t parent = 0;            // FILL: owning instance, or null for the root
    std::uint32_t class_name = 0;        // FILL: const char* holding the class name
    std::uint32_t data_model = 0;        // FILL: address of the DataModel pointer

    [[nodiscard]] bool complete() const noexcept {
        return name != 0 && children_begin != 0 && children_end != 0;
    }
};

struct Limits {
    // A corrupted child vector can point at itself. Both caps are existence
    // proofs, not tuning: a graph larger than this is a bad read, not a game.
    std::size_t max_depth = 16;
    std::size_t max_nodes = 20000;
    std::size_t max_children = 4096;
    std::size_t max_name = 256;
};

// True when the whole range is committed and readable. Used before every
// dereference: the offsets come from a binary that may not match this client.
bool readable(const void* address, std::size_t bytes);

class Walker {
public:
    Walker(Offsets offsets, Limits limits = {});

    [[nodiscard]] bool valid() const noexcept { return offsets_.complete(); }
    [[nodiscard]] const Offsets& offsets() const noexcept { return offsets_; }
    [[nodiscard]] const Limits& limits() const noexcept { return limits_; }

    bool name(const void* instance, std::string& out) const;
    bool class_name(const void* instance, std::string& out) const;
    bool children(const void* instance, std::vector<const void*>& out) const;
    const void* parent(const void* instance) const;

    // Depth-first from root. The visitor returns false to stop the walk. The
    // return value is how many instances were visited.
    std::size_t walk(const void* root,
                     const std::function<bool(const void*, const std::string&, std::size_t)>& visit) const;

    // Finds the first instance with this name, bounded by the same limits.
    const void* find(const void* root, const std::string& name) const;

private:
    Offsets offsets_;
    Limits  limits_;
};

}  // namespace potassium::game
