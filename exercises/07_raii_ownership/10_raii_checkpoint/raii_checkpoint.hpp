// raii_checkpoint: Checkpoint: the asset manager
//
// Checkpoint! You build the heart of a small game engine: pictures from a C
// library, a cache that shares them, and a tree of things on the screen.
//
//     TextureCache ┄┄weak┄┄► Texture ◄──shared── Node "hero"
//                                                 │ unique (children)
//                                                 ▼
//                                                Node "sword" ┄┄parent┄┄► "hero"
//
// Decide for each arrow who owns, who shares and who only looks.
//
// YOUR TASK:
//   1. Texture owns one gfx_texture (see gfx.hpp). The constructor throws
//      std::runtime_error, naming the path, if loading fails. No copies.
//   2. TextureCache::get loads each picture once and shares it while anybody
//      uses it. The cache itself doesn't keep pictures alive: when the last
//      user is gone, the picture is freed, and the next get loads it again.
//   3. Node owns its children and knows its parent (nullptr at the top).
//        - add_child adds a child at the end and returns it. The reference
//          stays valid when more children are added.
//        - path returns the names from the top: "world/hero/sword".
//        - remove_child takes the child with this name out and gives it to the
//          caller. It has no parent then. Empty pointer if there is none.
//   4. spawn_all adds one child per Spec to `parent`, all or nothing: if a
//      picture is missing, the exception goes on to the caller, and `parent`
//      has the same children as before.
// You may add private members and helper types. gfx_free appears only once.
//
// Check it:  ./cppling check raii_checkpoint
// Stuck?     ./cppling hint raii_checkpoint

#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "gfx.hpp"

class Texture {
public:
    explicit Texture(const std::string& path) {
        // TODO
        (void)path;
    }

    int width() const { return 0; }  // TODO: ask gfx_width
};

class TextureCache {
public:
    std::shared_ptr<const Texture> get(const std::string& path) {
        // TODO
        (void)path;
        return nullptr;
    }
};

class Node {
public:
    explicit Node(std::string name, std::shared_ptr<const Texture> texture = nullptr)
        : name_(std::move(name)), texture_(std::move(texture)) {}

    // Children point to their parent, so a node must stay where it is.
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    const std::string& name() const { return name_; }
    const std::shared_ptr<const Texture>& texture() const { return texture_; }
    const Node* parent() const { return nullptr; }  // TODO
    std::size_t child_count() const { return 0; }   // TODO

    Node& add_child(std::string name, std::shared_ptr<const Texture> texture = nullptr) {
        // TODO
        (void)name;
        (void)texture;
        return *this;
    }

    std::unique_ptr<Node> remove_child(const std::string& name) {
        // TODO
        (void)name;
        return nullptr;
    }

    std::string path() const {
        // TODO
        return name_;
    }

private:
    std::string name_;
    std::shared_ptr<const Texture> texture_;
};

struct Spec {
    std::string name;
    std::string picture;
};

inline void spawn_all(Node& parent, TextureCache& cache, const std::vector<Spec>& specs) {
    // TODO
    (void)parent;
    (void)cache;
    (void)specs;
}
