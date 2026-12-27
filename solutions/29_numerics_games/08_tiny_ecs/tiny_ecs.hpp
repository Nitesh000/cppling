// tiny_ecs: solution

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

struct Entity {
    std::uint32_t index = 0;
    std::uint32_t generation = 0;
    bool operator==(const Entity&) const = default;
};

// So that the registry can remove components without knowing their type.
struct AnySet {
    virtual ~AnySet() = default;
    virtual void remove(std::uint32_t entity) = 0;
};

template <class T>
class SparseSet : public AnySet {
public:
    // Adds the component, or replaces the old one.
    T& set(std::uint32_t entity, T value) {
        if (T* old = get(entity)) return *old = std::move(value);
        if (entity >= sparse_.size()) sparse_.resize(entity + 1, none);
        sparse_[entity] = static_cast<std::uint32_t>(data_.size());
        owners_.push_back(entity);
        data_.push_back(std::move(value));
        return data_.back();
    }

    // nullptr if the entity has none. The pointer is valid until the next set or
    // remove.
    T* get(std::uint32_t entity) {
        if (entity >= sparse_.size() || sparse_[entity] == none) return nullptr;
        return &data_[sparse_[entity]];
    }

    void remove(std::uint32_t entity) override {
        if (!get(entity)) return;
        const std::uint32_t hole = sparse_[entity];
        const std::uint32_t last = static_cast<std::uint32_t>(data_.size()) - 1;
        // Without this `if`, removing the last one would move it onto itself. That
        // leaves many types, such as std::vector, in an empty state.
        if (hole != last) {
            data_[hole] = std::move(data_[last]);
            owners_[hole] = owners_[last];
            sparse_[owners_[hole]] = hole;
        }
        data_.pop_back();
        owners_.pop_back();
        sparse_[entity] = none;
    }

    std::span<T> data() { return data_; }
    std::span<const std::uint32_t> owners() const { return owners_; }

private:
    static constexpr std::uint32_t none = 0xFFFFFFFF;
    std::vector<std::uint32_t> sparse_;
    std::vector<std::uint32_t> owners_;
    std::vector<T> data_;
};

class Registry {
public:
    Entity create() {
        if (!free_.empty()) {
            const std::uint32_t index = free_.back();
            free_.pop_back();
            return {index, generations_[index]};
        }
        generations_.push_back(0);
        return {static_cast<std::uint32_t>(generations_.size() - 1), 0};
    }

    void destroy(Entity e) {
        if (!alive(e)) return;  // or a second destroy would put it on the list twice
        for (auto& [type, set] : sets_) set->remove(e.index);
        ++generations_[e.index];  // from now on, all old handles are invalid
        free_.push_back(e.index);
    }

    bool alive(Entity e) const {
        return e.index < generations_.size() && generations_[e.index] == e.generation;
    }

    template <class T>
    void add(Entity e, T value) {
        if (alive(e)) set_of<T>().set(e.index, std::move(value));
    }

    template <class T>
    T* get(Entity e) {
        return alive(e) ? set_of<T>().get(e.index) : nullptr;
    }

    template <class T>
    void remove(Entity e) {
        if (alive(e)) set_of<T>().remove(e.index);
    }

    template <class First, class... Rest, class F>
    void each(F&& f) {
        // Run over the dense array of the first type and look up the others. So it
        // pays to name the rarest component first. Libraries such as EnTT pick the
        // smallest set by themselves.
        auto& first = set_of<First>();
        const auto owners = first.owners();
        const auto data = first.data();
        for (std::size_t i = 0; i < owners.size(); ++i) {
            const std::uint32_t index = owners[i];
            // The lambda gives the pack of pointers a name, so each lookup happens
            // only once.
            [&](auto*... rest) {
                if ((rest && ...)) f(Entity{index, generations_[index]}, data[i], *rest...);
            }(set_of<Rest>().get(index)...);
        }
    }

private:
    template <class T>
    SparseSet<T>& set_of() {
        auto& set = sets_[std::type_index(typeid(T))];
        if (!set) set = std::make_unique<SparseSet<T>>();
        return static_cast<SparseSet<T>&>(*set);
    }

    std::unordered_map<std::type_index, std::unique_ptr<AnySet>> sets_;
    std::vector<std::uint32_t> generations_;  // for each index, the current generation
    std::vector<std::uint32_t> free_;         // indexes of dead entities
};
