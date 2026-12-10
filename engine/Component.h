#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <utility>

namespace ECSEngine {
template <typename T>
class ComponentStorage {
public:
    bool Has(std::size_t index) const { return index < mStorage.size() && mStorage[index]; }

    T& Get(std::size_t index) { return *mStorage[index]; }
    const T& Get(std::size_t index) const { return *mStorage[index]; }

    T* TryGet(std::size_t index) { return Has(index) ? &*mStorage[index] : nullptr; }

    T& Set(std::size_t index, T&& value) {
        if (index >= mStorage.size()) mStorage.resize(index + 1);
        mStorage[index].emplace(std::move(value));
        return *mStorage[index];
    }

    void Remove(std::size_t index) {
        if (index < mStorage.size()) mStorage[index].reset();
    }

    void Clear() { mStorage.clear(); }

    std::size_t Size() const { return mStorage.size(); }

private:
    std::deque<std::optional<T>> mStorage;
};
}
