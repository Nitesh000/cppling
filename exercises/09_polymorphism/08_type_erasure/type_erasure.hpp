// type_erasure: Anything that can draw itself
//
// With virtual functions every type must inherit from your base class. An `int`
// can't, and neither can a class from somebody else's library. And you have to
// juggle with pointers, since base objects can't be stored by value.
//
// Type erasure combines the best of both. std::function is the famous example:
// it stores a lambda, a function pointer, or any object that can be called, and
// yet it is one ordinary type that you can copy. Inside there is a small class
// hierarchy, which nobody outside ever sees:
//
//     Drawable ──unique_ptr──► Concept       abstract: draw(), clone()
//                                 ▲
//                        ┌────────┴────────┐
//                   Model<Smiley>     Model<int>     made by the compiler for
//                   [ a Smiley ]      [ an int ]     each type that you put in
//
// Model<T> holds a T and forwards each virtual call to it.
//
// YOUR TASK: finish Drawable, so it can hold any copyable type T for which a
// function `std::string draw_to_text(const T&)` exists.
//   - draw() returns the text of the object inside.
//   - Copying a Drawable copies the object inside (use clone).
//   - Moving is cheap: it copies nothing.
//   - The constructor moves its argument into the Model.
// The structs Concept and Model are prepared. Their bodies are missing.
//
// Check it:  ./cppling check type_erasure
// Stuck?     ./cppling hint type_erasure

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

class Drawable {
public:
    template <class T>
    Drawable(T object) {
        // TODO: create a Model<T> that takes over the object
        (void)object;
    }

    Drawable(const Drawable& other) {
        // TODO
        (void)other;
    }
    Drawable& operator=(const Drawable& other) {
        // TODO
        (void)other;
        return *this;
    }
    Drawable(Drawable&&) noexcept = default;
    Drawable& operator=(Drawable&&) noexcept = default;

    std::string draw() const {
        // TODO
        return "";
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
            // TODO: call draw_to_text for the object
            return "";
        }
        std::unique_ptr<Concept> clone() const override {
            // TODO
            return nullptr;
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
