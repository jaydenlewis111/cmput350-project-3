#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace ECSEngine {
using EntityID = std::uint64_t;

constexpr EntityID kNullEntity = std::numeric_limits<EntityID>::max();

inline std::size_t EntityIndex(EntityID id) { return static_cast<std::size_t>(id & 0xffffffffu); }
inline std::uint32_t EntityGeneration(EntityID id) { return static_cast<std::uint32_t>(id >> 32); }
inline EntityID MakeEntityID(std::size_t index, std::uint32_t generation) {
    return (static_cast<EntityID>(generation) << 32) | static_cast<EntityID>(index);
}
}
