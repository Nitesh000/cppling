// checkpoint_drawing: solution

#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

struct Circle {
    int x, y, r;
    bool operator==(const Circle&) const = default;
};
struct Rect {
    int x, y, w, h;
    bool operator==(const Rect&) const = default;
};
using Shape = std::variant<Circle, Rect>;

template <class... Fs>
struct overloaded : Fs... {
    using Fs::operator()...;
};

inline Shape parse_shape(const std::string& line) {
    std::istringstream in(line);
    std::string kind;
    in >> kind;

    // Read first, decide later. `in >> std::ws` followed by eof() finds text
    // that is left over.
    std::optional<Shape> out;
    if (kind == "circle") {
        Circle c{};
        if (in >> c.x >> c.y >> c.r && c.r > 0) out = c;
    } else if (kind == "rect") {
        Rect r{};
        if (in >> r.x >> r.y >> r.w >> r.h && r.w > 0 && r.h > 0) out = r;
    }
    if (out && !in.eof()) in >> std::ws;
    if (!out || !in.eof()) throw std::invalid_argument("not a shape: \"" + line + "\"");
    return *out;
}

inline long area(const Shape& s) {
    return std::visit(overloaded{
                          [](const Circle& c) { return 3L * c.r * c.r; },
                          [](const Rect& r) { return 1L * r.w * r.h; },
                      },
                      s);
}

inline Shape moved(const Shape& s, int dx, int dy) {
    // Both kinds have x and y, so here one generic lambda says it best.
    return std::visit(
        [&](auto copy) -> Shape {
            copy.x += dx;
            copy.y += dy;
            return copy;
        },
        s);
}

class Drawing {
public:
    using Listener = std::function<void(const std::string&)>;
    using Renderer = std::function<std::string(int id, const Shape&)>;

    void on_change(Listener l) { listeners_.push_back(std::move(l)); }

    int add(Shape s) {
        const int id = next_id_++;
        run({id, std::nullopt, std::move(s)});
        return id;
    }
    bool remove(int id) {
        auto it = shapes_.find(id);
        if (it == shapes_.end()) return false;
        run({id, it->second, std::nullopt});
        return true;
    }
    bool move(int id, int dx, int dy) {
        auto it = shapes_.find(id);
        if (it == shapes_.end()) return false;
        run({id, it->second, moved(it->second, dx, dy)});
        return true;
    }

    bool undo() {
        if (done_ == 0) return false;
        const Change c = steps_[--done_];
        set(c.id, c.before, c.after);
        return true;
    }
    bool redo() {
        if (done_ == steps_.size()) return false;
        const Change c = steps_[done_++];
        set(c.id, c.after, c.before);
        return true;
    }

    const std::map<int, Shape>& shapes() const { return shapes_; }

    std::string render(const Renderer& r) const {
        std::string out;
        for (auto& [id, s] : shapes_) out += r(id, s) + "\n";
        return out;
    }

private:
    // All three commands are the same thing: a shape before and a shape after.
    // One small struct replaces a class hierarchy with three classes, because
    // undo is just the change the other way round.
    struct Change {
        int id;
        std::optional<Shape> before, after;
    };

    void run(Change c) {
        steps_.resize(done_);
        steps_.push_back(c);
        ++done_;
        // The history is complete before anybody hears about it: a listener may
        // start the next change right away. That is also why `c` is a copy.
        // A reference into steps_ would dangle once the vector grows.
        set(c.id, c.after, c.before);
    }

    void set(int id, const std::optional<Shape>& now, const std::optional<Shape>& before) {
        if (now) shapes_.insert_or_assign(id, *now);
        else shapes_.erase(id);
        const std::string what = !now ? "removed " : before ? "moved " : "added ";
        // By index and with a copy: a listener may add another listener.
        for (std::size_t i = 0; i < listeners_.size(); ++i) {
            const Listener l = listeners_[i];
            l(what + std::to_string(id));
        }
    }

    std::map<int, Shape> shapes_;
    std::vector<Change> steps_;
    std::size_t done_ = 0;  // steps_[0, done_) are applied
    std::vector<Listener> listeners_;
    int next_id_ = 1;
};
