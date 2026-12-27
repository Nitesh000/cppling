// type_erasure: solution

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

class Drawable {
public:
    template <class T>
    // Not explicit, so `picture.push_back(Smiley{})` works. T is known only
    // here, at the moment of creation. Afterwards the outside sees a Drawable,
    // the type is "erased", and only the Model remembers it.
    Drawable(T object) : self_(std::make_unique<Model<T>>(std::move(object))) {}

    // A moved-from Drawable has no object, so we look before we clone.
    Drawable(const Drawable& other) : self_(other.self_ ? other.self_->clone() : nullptr) {}

    // Copy, then move the copy in. Safe for a = a, and if clone throws, the old
    // object is still there.
    Drawable& operator=(const Drawable& other) {
        Drawable copy(other);
        self_ = std::move(copy.self_);
        return *this;
    }
    Drawable(Drawable&&) noexcept = default;
    Drawable& operator=(Drawable&&) noexcept = default;

    std::string draw() const {
        return self_->draw();
    }

private:
    struct Concept {
        virtual ~Concept() = default;
        virtual std::string draw() const = 0;
        virtual std::unique_ptr<Concept> clone() const = 0;
    };

    template <class T>
    struct Model final : Concept {
        T object;

        explicit Model(T o) : object(std::move(o)) {}

        std::string draw() const override {
            // Found by argument-dependent lookup in the namespace of T. So you
            // can add a drawing function to a type that you can't change.
            return draw_to_text(object);
        }
        std::unique_ptr<Concept> clone() const override {
            return std::make_unique<Model>(object);
        }
    };

    std::unique_ptr<Concept> self_;
};

// Draws everything, one line each.
inline std::string draw_all(const std::vector<Drawable>& picture) {
    std::string out;
    for (const auto& d : picture) out += d.draw() + "\n";
    return out;
}

// std::function, std::any, std::move_only_function and the loggers and
// executors of many libraries work like this. Real implementations add a small
// buffer inside the object, so small types need no allocation. You'll build that
// later in the course.
