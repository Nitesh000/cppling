// raii_checkpoint: solution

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
    explicit Texture(const std::string& path) : handle_(gfx_load(path.c_str())) {
        if (!handle_) throw std::runtime_error("cannot load the picture '" + path + "'");
    }

    int width() const { return gfx_width(handle_.get()); }

private:
    // The unique_ptr makes the class non-copyable and frees the texture, so
    // Texture follows the rule of zero.
    struct Free {
        void operator()(gfx_texture* t) const { gfx_free(t); }
    };
    std::unique_ptr<gfx_texture, Free> handle_;
};

class TextureCache {
public:
    std::shared_ptr<const Texture> get(const std::string& path) {
        // One lookup, one lock. Asking expired() and then lock() would be two
        // steps where one does the job.
        if (auto it = known_.find(path); it != known_.end())
            if (auto texture = it->second.lock()) return texture;
        // Load before touching the map: if this throws, the cache is unchanged.
        // const Texture: many share it, so nobody should be able to change it.
        auto texture = std::make_shared<const Texture>(path);
        known_[path] = texture;
        return texture;
    }

private:
    // Expired entries stay in the map. They are tiny, but a server that runs
    // for months would sweep them out from time to time.
    std::map<std::string, std::weak_ptr<const Texture>> known_;
};

class Node {
public:
    explicit Node(std::string name, std::shared_ptr<const Texture> texture = nullptr)
        : name_(std::move(name)), texture_(std::move(texture)) {}

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    const std::string& name() const { return name_; }
    const std::shared_ptr<const Texture>& texture() const { return texture_; }
    const Node* parent() const { return parent_; }
    std::size_t child_count() const { return children_.size(); }

    Node& add_child(std::string name, std::shared_ptr<const Texture> texture = nullptr) {
        auto child = std::make_unique<Node>(std::move(name), std::move(texture));
        child->parent_ = this;
        children_.push_back(std::move(child));
        return *children_.back();
    }

    std::unique_ptr<Node> remove_child(const std::string& name) {
        for (auto it = children_.begin(); it != children_.end(); ++it) {
            if ((*it)->name_ != name) continue;
            auto child = std::move(*it);
            children_.erase(it);
            child->parent_ = nullptr;
            return child;
        }
        return nullptr;
    }

    std::string path() const { return parent_ ? parent_->path() + "/" + name_ : name_; }

private:
    std::string name_;
    std::shared_ptr<const Texture> texture_;
    // A raw pointer is right for the parent: it owns us, so it always lives
    // longer, and remove_child resets the pointer when that ends.
    Node* parent_ = nullptr;
    // unique_ptr and not plain Node: the vector may move its elements when it
    // grows, but the nodes themselves never change their address.
    std::vector<std::unique_ptr<Node>> children_;
};

struct Spec {
    std::string name;
    std::string picture;
};

inline void spawn_all(Node& parent, TextureCache& cache, const std::vector<Spec>& specs) {
    // First do everything that can go wrong, then change the world. This is the
    // simplest way to "all or nothing": nothing has to be undone. A scope guard
    // that removes the added children is the alternative.
    std::vector<std::shared_ptr<const Texture>> textures;
    textures.reserve(specs.size());
    for (const auto& s : specs) textures.push_back(cache.get(s.picture));
    for (std::size_t i = 0; i < specs.size(); ++i) parent.add_child(specs[i].name, std::move(textures[i]));
    // Only running out of memory could still interrupt the second loop. Most
    // programs accept that. Yours can be stricter with a guard on top.
}
