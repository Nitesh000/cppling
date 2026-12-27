// checkpoint_release_pipeline: solution

#pragma once

#include <algorithm>
#include <cstddef>
#include <exception>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

struct Step {
    std::string name;
    std::vector<std::string> needs;
    int retries = 0;
};

enum class Status { Passed, Failed, Skipped };

struct Target {
    virtual ~Target() = default;
    virtual void shift(int percent) = 0;  // how much of the traffic the new version gets
    virtual bool healthy() = 0;
};

// Topological sorting in layers (Kahn's algorithm in its simplest form). It is
// quadratic, and that is fine: pipelines have dozens of steps, not millions.
inline std::vector<std::vector<std::string>> plan(const std::vector<Step>& steps) {
    std::map<std::string, const Step*> waiting;  // sorted by name
    for (auto& s : steps)
        if (!waiting.emplace(s.name, &s).second) throw std::invalid_argument("duplicate step \"" + s.name + "\"");
    for (auto& s : steps)
        for (auto& n : s.needs)
            if (!waiting.contains(n)) throw std::invalid_argument("step \"" + s.name + "\" needs unknown \"" + n + "\"");

    std::vector<std::vector<std::string>> waves;
    while (!waiting.empty()) {
        std::vector<std::string> wave;
        for (auto& [name, step] : waiting)
            if (std::ranges::none_of(step->needs, [&](auto& n) { return waiting.contains(n); })) wave.push_back(name);
        if (wave.empty()) {
            // Nobody can start, so everybody left waits for a circle.
            std::string text = "circle: ";
            for (auto& [name, _] : waiting) text += (text.back() == '"' ? ", \"" : "\"") + name + "\"";
            throw std::invalid_argument(text);
        }
        // Remove the wave only when it is complete. Otherwise "b needs a" would
        // end up in the same wave as a.
        for (auto& name : wave) waiting.erase(name);
        waves.push_back(std::move(wave));
    }
    return waves;
}

inline std::map<std::string, Status> run(const std::vector<Step>& steps, const std::function<bool(const std::string&)>& execute) {
    std::map<std::string, const Step*> by_name;
    for (auto& s : steps) by_name[s.name] = &s;

    auto try_step = [&](const Step& s) {
        for (int attempt = 0; attempt <= s.retries; ++attempt) {
            try {
                if (execute(s.name)) return Status::Passed;
            } catch (const std::exception&) {
                // The same as false. A real pipeline would keep the text.
            }
        }
        return Status::Failed;
    };

    std::map<std::string, Status> result;
    for (auto& wave : plan(steps))
        for (auto& name : wave) {
            const Step& s = *by_name.at(name);
            // A skipped step counts like a failed one here, so the skipping
            // travels through the whole graph by itself.
            const bool ready = std::ranges::all_of(s.needs, [&](auto& n) { return result.at(n) == Status::Passed; });
            result[name] = ready ? try_step(s) : Status::Skipped;
        }
    return result;
}

inline bool rollout(Target& target, const std::vector<int>& stages) {
    const bool rising = std::ranges::adjacent_find(stages, std::ranges::greater_equal{}) == stages.end();
    if (stages.empty() || stages.front() <= 0 || stages.back() != 100 || !rising)
        throw std::invalid_argument("the stages must rise from above 0 to 100");

    try {
        for (int percent : stages) {
            target.shift(percent);
            if (!target.healthy()) throw std::runtime_error("not healthy");
        }
        return true;
    } catch (const std::exception&) {
        // One way back for all problems. "We don't know" counts as "ill".
    }

    // The way back is the most important code here, and the least used. That is why
    // good teams practise it, instead of hoping.
    for (int attempt = 0; attempt < 3; ++attempt) {
        try {
            target.shift(0);
            return false;
        } catch (const std::exception&) {
        }
    }
    throw std::runtime_error("rollback failed");
}
