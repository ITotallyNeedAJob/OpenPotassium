-- Executed by the module's own environment through tools/selftest --script.
-- Every call below is served by the executor API installed into the thread,
-- so a failure here is a failure of the same path a user script takes.

local env = getgenv()
assert(type(env) == 'table', 'getgenv returned no table')

env.runs = (env.runs or 0) + 1
assert(env.runs == 1, 'getgenv did not persist between statements')

local identity = getthreadidentity()
assert(identity == 7, 'identity was ' .. tostring(identity))

local total = 0
for i = 1, 100 do
    total += i
end
assert(total == 5050, 'loop arithmetic wrong: ' .. tostring(total))

local ok, message = pcall(function()
    error('expected failure')
end)
assert(ok == false and tostring(message):find('expected failure') ~= nil,
       'pcall did not report the error')

print('script ran: identity', identity, 'sum', total)
