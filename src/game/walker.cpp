#include "Game.h"

#include <windows.h>

namespace potassium::game {
namespace {

template <typename T>
bool load(const void* instance, std::uint32_t offset, T& out) {
    if (instance == nullptr) return false;
    const auto* address = static_cast<const std::uint8_t*>(instance) + offset;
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

        // Distance to the end of this region, so a range that crosses a page
        // boundary is validated on both sides rather than only at its start.
        const auto* region_end = static_cast<const std::uint8_t*>(info.BaseAddress) + info.RegionSize;
        const std::size_t span = static_cast<std::size_t>(region_end - cursor);
        if (span >= remaining) return true;
        remaining -= span;
        cursor = region_end;
    }
    return true;
}

Walker::Walker(Offsets offsets, Limits limits) : offsets_(offsets), limits_(limits) {}

bool Walker::name(const void* instance, std::string& out) const {
    const char* text = nullptr;
    if (!load(instance, offsets_.name, text)) return false;
    if (text == nullptr) return false;

    // strlen on an untrusted pointer is the classic way to fault a cheat; the
    // length is bounded by walking the committed bytes that actually exist.
    const std::size_t span = limits_.max_name;
    if (!readable(text, 1)) return false;
    std::size_t length = 0;
    while (length < span) {
        if (!readable(text + length, 1)) return false;
        if (text[length] == '\0') break;
        ++length;
    }
    out.assign(text, length);
    return true;
}

bool Walker::class_name(const void* instance, std::string& out) const {
    if (offsets_.class_name == 0) return false;
    const char* text = nullptr;
    if (!load(instance, offsets_.class_name, text)) return false;
    if (text == nullptr || !readable(text, 1)) return false;
    std::size_t length = 0;
    while (length < limits_.max_name) {
        if (!readable(text + length, 1)) return false;
        if (text[length] == '\0') break;
        ++length;
    }
    out.assign(text, length);
    return true;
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
    // A vector that claims millions of children is a misread, not a game.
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
        // Reverse so the traversal visits children in stored order.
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
