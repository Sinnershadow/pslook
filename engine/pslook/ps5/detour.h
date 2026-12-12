#pragma once
#include <cstdint>
bool InstallDetour(std::uint64_t target, void* destination, void** original);
