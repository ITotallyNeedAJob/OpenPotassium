#pragma once
// The instance API the recovered script actually calls.
//
// The spec is not invented: recovered/app.luau (ejected from Potassium.dll at
// file offset 0x447E5D, XOR 0xF4) calls exactly these, and nothing else:
//
//   game.GetChildren  game.IsA  game.IsDescendantOf  game:FindService
//   game.GameId  game.PlaceId  inst:GetChildren()  inst:GetDescendants()
//   inst:GetDebugId()  inst.Name  inst.ClassName  inst.Parent
//   cloneref  getnilinstances  gethiddenprop  getnspval  getbspval  getpcd
//   HttpService:JSONDecode  HttpService:HttpGet  HttpService:UrlEncode
//   encodeBase64
//
// The core here is pure C++ over games::Walker, so it is proven against a
// synthetic graph before anything is bound into Lua.

#include <string>
#include <vector>

#include "Game.h"

struct lua_State;

namespace potassium::game {

class InstanceApi {
public:
    InstanceApi(Walker walker, const void* root);

    [[nodiscard]] bool ready() const noexcept { return root_ != nullptr && walker_.valid(); }
    [[nodiscard]] const Walker& walker() const noexcept { return walker_; }
    [[nodiscard]] const void* root() const noexcept { return root_; }

    // Class comparison. The client's IsA is inheritance-aware; without the class
    // hierarchy table it is an exact match here, which is what the recovered
    // script relies on for the properties it reads.
    bool is_a(const void* instance, const std::string& class_name) const;
    bool is_descendant_of(const void* instance, const void* ancestor) const;

    std::vector<const void*> get_children(const void* instance) const;
    std::vector<const void*> get_descendants(const void* instance) const;

    // FindService: a child of the DataModel whose name matches.
    const void* find_service(const std::string& name) const;

    std::string name_of(const void* instance) const;
    std::string class_of(const void* instance) const;
    const void* parent_of(const void* instance) const;

private:
    Walker       walker_;
    const void*  root_ = nullptr;
};

// Installs `game` and the instance metatable into the table on top of the stack.
// The instance userdata is a lightuserdata pointer -- the walker owns nothing, so
// there is no lifetime to manage, and an instance that has been destroyed simply
// stops resolving.
void install_instance_api(lua_State* L, InstanceApi* api, int table_index);

// Pushes an array of instances onto the stack with the instance metatable,
// so getinstances() returns objects the script can call methods on.
void push_instance_table(lua_State* L, const std::vector<const void*>& instances);

}  // namespace potassium::game
