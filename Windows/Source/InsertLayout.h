#pragma once

namespace inserts
{
constexpr int count=4, slots=count+1, parameters=count*4;
// Keep the original mixer indices and saved slope/glide destinations (48/49).
constexpr int wet(int slot) { return slot<=2?slot:slot+5; }
constexpr int bypass(int slot) { return slot<=2?slot+4:slot+7; }
constexpr int destination(int slot,int param) { return (slot<=2?40:42)+(slot-1)*4+param; }
constexpr int offset(int d) { return d>=40&&d<=47?d-40:d>=50&&d<=57?d-42:-1; }
constexpr int destinations=58;
constexpr int secondCC=102;
}
