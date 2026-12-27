// A tiny model of what Kubernetes does with the answers of the probes. Read it,
// but don't change it.
#pragma once

#include <vector>

struct Pod {
    bool process_hangs = false;  // a deadlock: only a restart helps
    bool database_ok = true;     // the database is somewhere else, shared by all pods
    int warmup = 0;              // seconds until its cache is loaded
    int restarts = 0;
    int failed_live = 0, failed_ready = 0;
    bool gets_traffic = false;
};

struct Probes {
    bool live_checks_database = false;
    bool ready_checks_database = false;
    int startup_grace = 0;  // seconds without liveness checks after a start
};

class Cluster {
public:
    static constexpr int allowed_failures = 3, restart_warmup = 5;

    std::vector<Pod> pods;
    Probes probes;

    // One second. Each probe is asked once each second.
    void tick() {
        for (auto& p : pods) {
            const bool warm = p.warmup == 0;
            // While it warms up, this program answers no request at all.
            const bool live = !p.process_hangs && warm && (!probes.live_checks_database || p.database_ok);
            const bool ready = !p.process_hangs && warm && (!probes.ready_checks_database || p.database_ok);

            p.failed_ready = ready ? 0 : p.failed_ready + 1;
            if (ready) p.gets_traffic = true;
            if (p.failed_ready >= allowed_failures) p.gets_traffic = false;

            ++age_[&p - pods.data()];
            if (live || age_[&p - pods.data()] <= probes.startup_grace) p.failed_live = 0;
            else ++p.failed_live;

            if (p.warmup > 0) --p.warmup;
            if (p.failed_live >= allowed_failures) {  // kill it and start again
                p.process_hangs = false;
                p.warmup = restart_warmup;
                p.failed_live = p.failed_ready = 0;
                p.gets_traffic = false;
                ++p.restarts;
                age_[&p - pods.data()] = 0;
            }
        }
    }
    void run(int seconds) {
        for (int i = 0; i < seconds; ++i) tick();
    }

private:
    int age_[16] = {};
};
