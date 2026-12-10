-- Every assertion here is a named executor global doing its job. A hub script
-- reaches for these before it does anything else, so a missing or lying one is
-- not cosmetic: it is the reason a script silently stops half way.

local f = loadstring("return 6 * 7")
assert(type(f) == "function", "loadstring returns a function")
assert(f() == 42, "loaded chunk runs")

local bad, reason = loadstring("return +")
assert(bad == nil and type(reason) == "string", "syntax errors are values")

-- A hook target reachable by name: the replacement goes in the globals table.
function add(a, b) return a + b end
local original = hookfunction(add, function() return 100 end)
assert(add(1, 2) == 100, "hookfunction replaced the global")
assert(original(1, 2) == 3, "hookfunction returned the original")

local target = setmetatable({}, {__index = function() return "base" end})
local previous = hookmetamethod(target, "__index", function() return "hooked" end)
assert(target.anything == "hooked", "hookmetamethod installed")
assert(previous() == "base", "hookmetamethod returned the old handler")

assert(setreadonly(target, true) == nil, "setreadonly is callable")
assert(checkcaller() == true, "checkcaller is true inside the executor")
assert(type(getconnections(target)) == "table", "getconnections returns a table")
assert(setclipboard("potassium selftest") == true, "setclipboard writes")
queue_on_teleport("print('queued')")

local identity = getthreadidentity()
assert(identity >= 2, "identity is at least replicated")

print("api ok identity=" .. tostring(identity))
