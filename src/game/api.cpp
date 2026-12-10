#include "GameApi.h"

#include <lua.h>
#include <lualib.h>

#include <cstdio>

namespace potassium::game {
namespace {

InstanceApi* api_of(lua_State* L) {
    return static_cast<InstanceApi*>(lua_touserdata(L, lua_upvalueindex(1)));
}

const void* instance_at(lua_State* L, int index) {
    if (lua_type(L, index) != LUA_TLIGHTUSERDATA) return nullptr;
    return lua_touserdata(L, index);
}

void push_instance(lua_State* L, const void* instance) {
    if (instance == nullptr) {
        lua_pushnil(L);
        return;
    }
    lua_pushlightuserdata(L, const_cast<void*>(instance));
    luaL_getmetatable(L, "PotassiumInstance");
    lua_setmetatable(L, -2);
}

void push_instance_list(lua_State* L, const std::vector<const void*>& list) {
    lua_createtable(L, static_cast<int>(list.size()), 0);
    int index = 1;
    for (const void* instance : list) {
        push_instance(L, instance);
        lua_rawseti(L, -2, index++);
    }
}

int l_children(lua_State* L) {
    InstanceApi* api = api_of(L);
    push_instance_list(L, api->get_children(instance_at(L, 1)));
    return 1;
}

int l_descendants(lua_State* L) {
    InstanceApi* api = api_of(L);
    push_instance_list(L, api->get_descendants(instance_at(L, 1)));
    return 1;
}

int l_isa(lua_State* L) {
    InstanceApi* api = api_of(L);
    const char* class_name = luaL_checkstring(L, 2);
    lua_pushboolean(L, api->is_a(instance_at(L, 1), class_name) ? 1 : 0);
    return 1;
}

int l_descendant_of(lua_State* L) {
    InstanceApi* api = api_of(L);
    lua_pushboolean(L, api->is_descendant_of(instance_at(L, 1), instance_at(L, 2)) ? 1 : 0);
    return 1;
}

int l_find_service(lua_State* L) {
    InstanceApi* api = api_of(L);
    const char* name = luaL_checkstring(L, 2);
    push_instance(L, api->find_service(name));
    return 1;
}

int l_debug_id(lua_State* L) {
    api_of(L);
    const void* instance = instance_at(L, 1);
    if (instance == nullptr) {
        lua_pushliteral(L, "");
        return 1;
    }
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%016llX",
                  static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(instance)));
    lua_pushstring(L, buffer);
    return 1;
}

int l_find_first_child(lua_State* L) {
    InstanceApi* api = api_of(L);
    const void* parent = instance_at(L, 1);
    const char* wanted = luaL_checkstring(L, 2);
    for (const void* child : api->get_children(parent)) {
        if (api->name_of(child) == wanted) {
            push_instance(L, child);
            return 1;
        }
    }
    lua_pushnil(L);
    return 1;
}

// __index: a property name is answered from the graph, a method name from the
// closure table. Everything else is nil rather than an error, which is what the
// recovered script expects when it probes for optional properties.
int l_instance_index(lua_State* L) {
    InstanceApi* api = api_of(L);
    const void* instance = instance_at(L, 1);
    const char* key = lua_tostring(L, 2);
    if (key == nullptr) {
        lua_pushnil(L);
        return 1;
    }
    const std::string name(key);

    if (name == "Name") {
        lua_pushstring(L, api->name_of(instance).c_str());
        return 1;
    }
    if (name == "ClassName") {
        lua_pushstring(L, api->class_of(instance).c_str());
        return 1;
    }
    if (name == "Parent") {
        push_instance(L, api->parent_of(instance));
        return 1;
    }

    struct Method { const char* name; lua_CFunction fn; };
    static const Method methods[] = {
        {"GetChildren", &l_children},
        {"GetDescendants", &l_descendants},
        {"IsA", &l_isa},
        {"IsDescendantOf", &l_descendant_of},
        {"FindFirstChild", &l_find_first_child},
        {"GetDebugId", &l_debug_id},
        {"FindService", &l_find_service},
    };
    for (const Method& method : methods) {
        if (name == method.name) {
            lua_pushlightuserdata(L, api);
            lua_pushcclosurek(L, method.fn, method.name, 1, nullptr);
            return 1;
        }
    }

    lua_pushnil(L);
    return 1;
}

int l_identity(lua_State* L) {
    lua_pushvalue(L, 1);
    return 1;
}

}  // namespace

InstanceApi::InstanceApi(Walker walker, const void* root) : walker_(std::move(walker)), root_(root) {}

std::string InstanceApi::name_of(const void* instance) const {
    std::string out;
    if (!walker_.name(instance, out)) return {};
    return out;
}

std::string InstanceApi::class_of(const void* instance) const {
    std::string out;
    if (!walker_.class_name(instance, out)) return {};
    return out;
}

const void* InstanceApi::parent_of(const void* instance) const { return walker_.parent(instance); }

bool InstanceApi::is_a(const void* instance, const std::string& class_name) const {
    const std::string actual = class_of(instance);
    return !actual.empty() && actual == class_name;
}

bool InstanceApi::is_descendant_of(const void* instance, const void* ancestor) const {
    if (instance == nullptr || ancestor == nullptr) return false;
    const void* cursor = instance;
    // Bounded by the walker's depth limit: a corrupt parent chain is a loop.
    for (std::size_t depth = 0; depth < walker_.limits().max_depth; ++depth) {
        const void* parent = walker_.parent(cursor);
        if (parent == nullptr) return false;
        if (parent == ancestor) return true;
        cursor = parent;
    }
    return false;
}

std::vector<const void*> InstanceApi::get_children(const void* instance) const {
    std::vector<const void*> out;
    walker_.children(instance, out);
    return out;
}

std::vector<const void*> InstanceApi::get_descendants(const void* instance) const {
    std::vector<const void*> out;
    walker_.walk(instance, [&](const void* node, const std::string&, std::size_t depth) {
        if (depth > 0) out.push_back(node);
        return true;
    });
    return out;
}

const void* InstanceApi::find_service(const std::string& name) const {
    if (root_ == nullptr) return nullptr;
    for (const void* child : get_children(root_)) {
        if (name_of(child) == name) return child;
    }
    return nullptr;
}

void push_instance_table(lua_State* L, const std::vector<const void*>& instances) {
    push_instance_list(L, instances);
}

void install_instance_api(lua_State* L, InstanceApi* api, int table_index) {
    const int top = lua_gettop(L);
    const int table = lua_absindex(L, table_index);

    luaL_newmetatable(L, "PotassiumInstance");
    lua_pushlightuserdata(L, api);
    lua_pushcclosurek(L, &l_instance_index, "__index", 1, nullptr);
    lua_setfield(L, -2, "__index");
    lua_pop(L, 1);

    if (api != nullptr && api->ready()) {
        push_instance(L, api->root());
    } else {
        lua_newtable(L);
    }
    lua_setfield(L, table, "game");

    // cloneref is identity for this executor: instances are plain pointers, so a
    // clone would have to allocate a wrapper that the walker cannot dereference.
    lua_pushcclosurek(L, &l_identity, "cloneref", 0, nullptr);
    lua_setfield(L, table, "cloneref");

    lua_settop(L, top);
}

}  // namespace potassium::game