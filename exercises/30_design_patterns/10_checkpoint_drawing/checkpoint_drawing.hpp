// checkpoint_drawing: Checkpoint: the heart of a drawing program
//
// Time to let the patterns work together. This is the part of a drawing program
// without a window: it can be tested, and any user interface can sit on top.
//
//     "circle 0 0 5" --factory--> Shape --command--> Drawing --observer--> screen
//                                            |
//                                       undo / redo
//
// YOUR TASK, step by step:
//
// 1. Factory: `parse_shape` reads "circle X Y R" or "rect X Y W H" (whole numbers
//    with spaces in between). Everything else, also a radius, width or height
//    that isn't positive, or text left over at the end, throws
//    std::invalid_argument.
// 2. Visitor: `area` (circle: 3 * R * R, we draw on a coarse grid) and `moved`,
//    which returns a copy at another place.
// 3. Commands: `add`, `remove` and `move` change the drawing and can be undone
//    and redone. Ids start at 1, count up, and are never used again, but redo
//    of an `add` brings the shape back under its old id. A new change clears the
//    redo list. `remove` and `move` of an unknown id return false and are not a
//    step.
// 4. Observer: functions given to `on_change` are called after every change,
//    also after undo and redo, with a text: "added 1", "removed 1", "moved 1".
//    Undoing an add says "removed 1", and so on. When a listener is called, the
//    drawing is already in its new state, and it may call the drawing again.
// 5. Strategy: `render` turns every shape into a line with the function it gets,
//    in the order of the ids, each line ending with '\n'.
//
// The private part is up to you.
//
// Check it:  ./cppling check checkpoint_drawing
// Stuck?     ./cppling hint checkpoint_drawing

#pragma once

#include <functional>
#include <map>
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

inline Shape parse_shape(const std::string& line) {
    // TODO
    return Circle{0, 0, 0};
}

inline long area(const Shape& s) {
    // TODO
    return 0;
}

inline Shape moved(const Shape& s, int dx, int dy) {
    // TODO
    return s;
}

class Drawing {
public:
    using Listener = std::function<void(const std::string&)>;
    using Renderer = std::function<std::string(int id, const Shape&)>;

    void on_change(Listener l) {
        // TODO
    }

    int add(Shape s) {
        // TODO
        return 0;
    }
    bool remove(int id) {
        // TODO
        return false;
    }
    bool move(int id, int dx, int dy) {
        // TODO
        return false;
    }

    bool undo() {
        // TODO
        return false;
    }
    bool redo() {
        // TODO
        return false;
    }

    const std::map<int, Shape>& shapes() const { return shapes_; }

    std::string render(const Renderer& r) const {
        // TODO
        return "";
    }

private:
    std::map<int, Shape> shapes_;
};
