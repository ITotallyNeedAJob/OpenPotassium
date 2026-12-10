function add(a, b) return a + b end
print("globals same: " .. tostring(add == _G.add) .. " genv: " .. tostring(add == getgenv().add))
print("type _G: " .. type(_G))