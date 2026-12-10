#pragma once

#include <cassert>
#include <cstdint>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "Component.h"
#include "Entity.h"

namespace ECSEngine {
template <typename T, typename... Ts>
constexpr bool kIsOneOf = (std::is_same_v<T, Ts> || ...);

template <typename... Components>
// Component references stay valid until that component is removed or its entity flushed.
class EntityManager {
public:
    EntityManager() = default;
    EntityManager(const EntityManager&) = delete;
    EntityManager& operator=(const EntityManager&) = delete;

    [[nodiscard]] EntityID CreateEntity(const std::string& name) {
        std::size_t index;
        if (!mFreeList.empty()) {
            index = mFreeList.back();
            mFreeList.pop_back();
        } else {
            index = mEntities.size();
            mEntities.push_back({});
        }
        EntityRecord& rec = mEntities[index];
        rec.alive = true;
        rec.name = name;
        ++mAliveCount;
        return MakeEntityID(index, rec.generation);
    }

    // Deferred: the entity is skipped at once but destroyed by FlushRemovals() (end of frame).
    void RemoveEntity(EntityID entity) {
        if (!IsAlive(entity)) return;
        mEntities[EntityIndex(entity)].alive = false;
        mPendingRemoval.push_back(EntityIndex(entity));
        --mAliveCount;
    }

    void FlushRemovals() {
        for (std::size_t index : mPendingRemoval) {
            std::apply([index](auto&... storage) { (storage.Remove(index), ...); }, mStorages);
            EntityRecord& rec = mEntities[index];
            rec.name.clear();
            ++rec.generation;
            mFreeList.push_back(index);
        }
        mPendingRemoval.clear();
    }

    void Clear() {
        std::apply([](auto&... storage) { (storage.Clear(), ...); }, mStorages);
        for (std::size_t i = 0; i < mEntities.size(); ++i) {
            if (mEntities[i].alive || IsPendingRemoval(i)) {
                ++mEntities[i].generation;
            }
            mEntities[i].alive = false;
        }
        mFreeList.clear();
        for (std::size_t i = mEntities.size(); i-- > 0;) mFreeList.push_back(i);
        mPendingRemoval.clear();
        mAliveCount = 0;
    }

    bool IsAlive(EntityID entity) const {
        if (entity == kNullEntity) return false;
        std::size_t index = EntityIndex(entity);
        return index < mEntities.size() && mEntities[index].alive &&
               mEntities[index].generation == EntityGeneration(entity);
    }

    const std::string& GetName(EntityID entity) const {
        return mEntities[EntityIndex(entity)].name;
    }

    std::size_t GetEntityCount() const { return mAliveCount; }

    std::size_t GetSlotCount() const { return mEntities.size(); }

    EntityID GetEntityAt(std::size_t index) const {
        if (index >= mEntities.size() || !mEntities[index].alive) return kNullEntity;
        return MakeEntityID(index, mEntities[index].generation);
    }

    template <typename T>
    T& AddComponent(EntityID entity, T component) {
        static_assert(kIsOneOf<T, Components...>, "Component type not registered in engine");
        assert(IsAlive(entity));
        return GetComponentStorage<T>().Set(EntityIndex(entity), std::move(component));
    }

    template <typename T>
    void RemoveComponent(EntityID entity) {
        static_assert(kIsOneOf<T, Components...>, "Component type not registered in engine");
        if (!IsAlive(entity)) return;
        GetComponentStorage<T>().Remove(EntityIndex(entity));
    }

    template <typename T>
    bool HasComponent(EntityID entity) const {
        static_assert(kIsOneOf<T, Components...>, "Component type not registered in engine");
        return IsAlive(entity) && std::get<ComponentStorage<T>>(mStorages).Has(EntityIndex(entity));
    }

    template <typename... T>
    bool HasComponents(EntityID entity) const {
        return (HasComponent<T>(entity) && ...);
    }

    template <typename T>
    T& GetComponent(EntityID entity) {
        static_assert(kIsOneOf<T, Components...>, "Component type not registered in engine");
        assert(HasComponent<T>(entity));
        return GetComponentStorage<T>().Get(EntityIndex(entity));
    }

    template <typename T>
    T* TryGetComponent(EntityID entity) {
        if (!IsAlive(entity)) return nullptr;
        return GetComponentStorage<T>().TryGet(EntityIndex(entity));
    }

    template <typename T>
    ComponentStorage<T>& GetComponentStorage() {
        static_assert(kIsOneOf<T, Components...>, "Component type not registered in engine");
        return std::get<ComponentStorage<T>>(mStorages);
    }

    template <typename... T, typename Func>
    void ForEach(Func&& func) {
        static_assert(sizeof...(T) > 0, "ForEach needs at least one component type");
        const std::size_t count = mEntities.size();
        for (std::size_t i = 0; i < count; ++i) {
            if (!mEntities[i].alive) continue;
            if (!(std::get<ComponentStorage<T>>(mStorages).Has(i) && ...)) continue;
            func(MakeEntityID(i, mEntities[i].generation),
                 std::get<ComponentStorage<T>>(mStorages).Get(i)...);
        }
    }

    template <typename T>
    EntityID FindFirst() {
        auto& storage = GetComponentStorage<T>();
        for (std::size_t i = 0; i < mEntities.size(); ++i) {
            if (mEntities[i].alive && storage.Has(i)) return MakeEntityID(i, mEntities[i].generation);
        }
        return kNullEntity;
    }

private:
    struct EntityRecord {
        bool alive = false;
        std::uint32_t generation = 0;
        std::string name;
    };

    bool IsPendingRemoval(std::size_t index) const {
        for (std::size_t p : mPendingRemoval)
            if (p == index) return true;
        return false;
    }

    std::vector<EntityRecord> mEntities;
    std::vector<std::size_t> mFreeList;
    std::vector<std::size_t> mPendingRemoval;
    std::size_t mAliveCount = 0;
    std::tuple<ComponentStorage<Components>...> mStorages;
};
}
