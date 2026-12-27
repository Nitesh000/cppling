#include "sensor_api.hpp"

#include <set>
#include <string>

struct sensor {
    int port;
    int reads;
};

namespace {
std::set<const sensor*>& open_ones() {
    static std::set<const sensor*> all;
    return all;
}
int wrong = 0;
int fail_after = -1;
}  // namespace

sensor* sensor_open(int port) {
    if (port < 1 || port > 9) return nullptr;
    auto* s = new sensor{port, 0};
    open_ones().insert(s);
    return s;
}

void sensor_close(sensor* s) {
    if (open_ones().erase(s) == 0) {
        ++wrong;  // closed twice, or nullptr
        return;
    }
    delete s;
}

int sensor_read(sensor* s) {
    if (fail_after >= 0 && s->reads >= fail_after) return -1;
    return s->port * 10 + s->reads++;
}

char* sensor_label(const sensor* s) {
    const std::string text = "sensor on port " + std::to_string(s->port);
    auto* out = static_cast<char*>(std::malloc(text.size() + 1));
    std::memcpy(out, text.c_str(), text.size() + 1);
    return out;
}

int sensors_open_now() { return static_cast<int>(open_ones().size()); }
int sensors_wrongly_closed() { return wrong; }
void sensor_fail_after(int reads) { fail_after = reads; }
