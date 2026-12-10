#include "Game.h"

#include <windows.h>

#include <cstring>

namespace potassium::game {
namespace {

template <typename T>
bool load(const void* base, std::uint32_t offset, T& out) {
    if (base == nullptr) return false;
    const auto* address = static_cast<const std::uint8_t*>(base) + offset;
    if (!readable(address, sizeof(T))) return false;
    out = *reinterpret_cast<const T*>(address);
    return true;
}

}  // namespace

bool readable(const void* address, std::size_t bytes) {
    if (address == nullptr || bytes == 0) return false;

    const auto* cursor = static_cast<const std::uint8_t*>(address);
    std::size_t remaining = bytes;
    while (remaining > 0) {
        MEMORY_BASIC_INFORMATION info = {};
        if (::VirtualQuery(cursor, &info, sizeof(info)) == 0) return false;
        if (info.State != MEM_COMMIT) return false;
        if ((info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) return false;

        // A range that crosses a page boundary must be validated on both sides.
        const auto* region_end = static_cast<const std::uint8_t*>(info.BaseAddress) + info.RegionSize;
        const std::size_t span = static_cast<std::size_t>(region_end - cursor);
        if (span >= remaining) return true;
        remaining -= span;
        cursor = region_end;
    }
    return true;
}

const void* resolve_data_model(const void* client_base, const Offsets& offsets) {
    if (client_base == nullptr || offsets.fake_data_model == 0) return nullptr;

    const void* fake = nullptr;
    if (!load(client_base, offsets.fake_data_model, fake) || fake == nullptr) return nullptr;

    const void* real = nullptr;
    if (!load(fake, offsets.real_data_model, real) || real == nullptr) return nullptr;
    return real;
}

Walker::Walker(Offsets offsets, Limits limits) : offsets_(offsets), limits_(limits) {}

bool Walker::read_string(std::uint32_t offset, StringKind kind, const void* base, std::string& out) const {
    if (base == nullptr) return false;
    const auto* field = static_cast<const std::uint8_t*>(base) + offset;

    if (kind == StringKind::RefString) {
        const void* target = nullptr;
        if (!load(base, offset, target) || target == nullptr) return false;
        return read_string(0, StringKind::StdString, target, out);
    }

    const char* text = nullptr;
    if (kind == StringKind::Pointer) {
        if (!load(base, offset, text) || text == nullptr) return false;
    } else {
        // std::string: { union { char buffer[16]; char* heap; }; size_t size; size_t capacity; }
        std::uint64_t size = 0;
        std::uint64_t capacity = 0;
        if (!readable(field, 32)) return false;
        std::memcpy(&size, field + 16, sizeof(size));
        std::memcpy(&capacity, field + 24, sizeof(capacity));
        if (size > limits_.max_name) return false;
        if (capacity >= 16) {
            std::memcpy(&text, field, sizeof(text));
            if (text == nullptr) return false;
        } else {
            text = reinterpret_cast<const char*>(field);
        }
        if (!readable(text, static_cast<std::size_t>(size) + 1)) return false;
        out.assign(text, static_cast<std::size_t>(size));
        return true;
    }

    if (!readable(text, 1)) return false;
    std::size_t length = 0;
    while (length < limits_.max_name) {
        if (!readable(text + length, 1)) return false;
        if (text[length] == '\0') break;
        ++length;
    }
    out.assign(text, length);
    return true;
}

bool Walker::name(const void* instance, std::string& out) const {
    return read_string(offsets_.name, offsets_.name_kind, instance, out);
}

bool Walker::class_name(const void* instance, std::string& out) const {
    const void* descriptor = nullptr;
    if (!load(instance, offsets_.class_descriptor, descriptor) || descriptor == nullptr) return false;
    return read_string(offsets_.class_name, offsets_.class_name_kind, descriptor, out);
}

bool Walker::children(const void* instance, std::vector<const void*>& out) const {
    out.clear();
    const void* begin = nullptr;
    const void* end = nullptr;
    if (!load(instance, offsets_.children_begin, begin)) return false;
    if (!load(instance, offsets_.children_end, end)) return false;
    if (begin == nullptr || end == nullptr) return true;  // a leaf, not a failure

    const auto* first = static_cast<const std::uint8_t*>(begin);
    const auto* last = static_cast<const std::uint8_t*>(end);
    if (last < first) return false;

    const std::size_t bytes = static_cast<std::size_t>(last - first);
    const std::size_t count = bytes / sizeof(void*);
    if (count > limits_.max_children) return false;
    if (!readable(first, count * sizeof(void*))) return false;

    out.reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        const void* child = reinterpret_cast<const void* const*>(first)[index];
        if (child != nullptr) out.push_back(child);
    }
    return true;
}

const void* Walker::parent(const void* instance) const {
    const void* value = nullptr;
    if (!load(instance, offsets_.parent, value)) return nullptr;
    return value;
}

std::size_t Walker::walk(
    const void* root,
    const std::function<bool(const void*, const std::string&, std::size_t)>& visit) const {
    if (root == nullptr || !offsets_.complete() || !visit) return 0;

    struct Frame {
        const void* node = nullptr;
        std::size_t depth = 0;
    };

    std::vector<Frame> stack;
    stack.push_back({root, 0});

    std::size_t visited = 0;
    while (!stack.empty()) {
        const Frame frame = stack.back();
        stack.pop_back();

        if (visited >= limits_.max_nodes) break;

        std::string label;
        if (!name(frame.node, label)) continue;
        ++visited;
        if (!visit(frame.node, label, frame.depth)) break;
        if (frame.depth + 1 > limits_.max_depth) continue;

        std::vector<const void*> kids;
        if (!children(frame.node, kids)) continue;
        for (auto it = kids.rbegin(); it != kids.rend(); ++it) {
            stack.push_back({*it, frame.depth + 1});
        }
    }
    return visited;
}

const void* Walker::find(const void* root, const std::string& wanted) const {
    const void* found = nullptr;
    walk(root, [&](const void* node, const std::string& label, std::size_t) {
        if (label != wanted) return true;
        found = node;
        return false;
    });
    return found;
}

}  // namespace potassium::game
