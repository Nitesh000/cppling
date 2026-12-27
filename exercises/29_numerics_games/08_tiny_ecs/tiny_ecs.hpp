// tiny_ecs: Entities, components, systems
//
// In a game, a door can be locked, a chest can burn, and a burning door can be
// locked too. Class hierarchies break down here. Big games use an ECS instead:
//
//     ENTITY      only a number: "thing 17"
//     COMPONENT   plain data: Position, Health, Burning
//     SYSTEM      code that runs over all entities with certain components
//
// Each kind of component lives in one dense array, so a system runs over memory
// from left to right, which processors love. A SPARSE SET makes that possible. It
// has three arrays:
//
//     sparse  [ -  0  -  -  1  2 ]    at entity number: where is my data?
//     owners  [ 1  4  5 ]             at that place: whose data is it?
//     data    [ A  B  C ]             the components, without holes
//
// To remove entity 1, move the LAST component into its place, and correct
// `sparse` for the entity that has moved.
//
// Numbers of dead entities are used again. So an Entity also has a GENERATION. It
// goes up when the entity dies, and old copies of the handle are recognised.
//
// YOUR TASK: complete `SparseSet`, and in `Registry` the functions `create`,
// `destroy`, `alive` and `each`. The rest of the registry is ready.
//   - `create` uses the number of a dead entity again, if there is one.
//   - `destroy` also removes all its components. A dead entity is ignored.
//   - `each<A, B...>(f)` calls f(Entity, A&, B&...) for each entity that has all of
//     them. `f` won't add or remove anything.
//
// Check it:  ./cppling check tiny_ecs
// Stuck?     ./cppling hint tiny_ecs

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
        (void)entity;
        static T dummy;
        return dummy = std::move(value);  // TODO
    }

    // nullptr if the entity has none. The pointer is valid until the next set or
    // remove.
    T* get(std::uint32_t entity) {
        (void)entity;
        return nullptr;  // TODO
    }

    void remove(std::uint32_t entity) override {
        (void)entity;  // TODO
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
        return {};  // TODO
    }

    void destroy(Entity e) {
        (void)e;  // TODO
    }

    bool alive(Entity e) const {
        (void)e;
        return true;  // TODO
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
        (void)f;  // TODO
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
