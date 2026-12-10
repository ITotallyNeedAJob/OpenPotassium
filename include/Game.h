#pragma once
// Instance walk.
//
// Offsets here come from a published dump for the exact client build, not from a
// guess: build version-70bb79661b974de9 (0.750.0.7502041), tier verified.
//   Instance::Name            0x00   (MSVC std::string, inline)
//   Instance::Parent          0x60
//   Instance::ChildrenStart   0x70   (vector begin; end is +0x08 within it)
//   Instance::ClassDescriptor 0x18   (pointer to the descriptor)
//   ClassDescriptor::ClassName 0x08  (MSVC std::string)
//   FakeDataModel::Pointer    0x9B1EF88 (RVA), RealDataModel 0x1F8
//
// The walk itself is offset-agnostic and tested against a synthetic graph.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace potassium::game {

// Roblox stores text in MSVC std::string: 16 bytes of inline buffer, size at
// 0x10, capacity at 0x18. A capacity below 16 means the buffer is inline.
//
// Instance names are the exception: 0x00 cannot hold a 32-byte std::string
// because the class descriptor pointer sits at 0x18, so a name is a reference
// (an atomic shared string) whose target is the std::string itself.
enum class StringKind { Pointer, StdString, RefString };

struct Offsets {
    std::uint32_t name = 0x00;
    StringKind    name_kind = StringKind::RefString;

    std::uint32_t parent = 0x60;

    std::uint32_t children_begin = 0x70;
    std::uint32_t children_end = 0x78;

    std::uint32_t class_descriptor = 0x18;
    std::uint32_t class_name = 0x08;
    StringKind    class_name_kind = StringKind::StdString;

    // FakeDataModel: a static RVA holding the fake pointer; the real DataModel
    // is one dereference plus this offset inside it.
    std::uint32_t fake_data_model = 0x9B1EF88;
    std::uint32_t real_data_model = 0x1F8;

    [[nodiscard]] bool complete() const noexcept {
        return children_begin != 0 && children_end != 0;
    }
};

struct Limits {
    std::size_t max_depth = 16;
    std::size_t max_nodes = 20000;
    std::size_t max_children = 4096;
    std::size_t max_name = 256;
};

bool readable(const void* address, std::size_t bytes);

// Resolves the live DataModel from the client module base. Returns nullptr when
// the module does not expose the fake pointer -- that is a version mismatch, not
// a crash, and the caller keeps an unready instance api.
const void* resolve_data_model(const void* client_base, const Offsets& offsets);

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

    std::size_t walk(const void* root,
                     const std::function<bool(const void*, const std::string&, std::size_t)>& visit) const;

    const void* find(const void* root, const std::string& name) const;

private:
    bool read_string(std::uint32_t offset, StringKind kind, const void* base, std::string& out) const;

    Offsets offsets_;
    Limits  limits_;
};

}  // namespace potassium::game
