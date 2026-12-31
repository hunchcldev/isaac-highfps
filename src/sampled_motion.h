#pragma once
#include <cstdint>

namespace sampled {

inline float Phase(double now, double start, double period) {
    const double t = (now - start) / period;
    return t <= 0 ? 0.f : t >= 1 ? 1.f : float(t);
}

inline float Mix(float from, float to, float t) {
    return from + (to - from) * t;
}

struct Player {
    uintptr_t id = 0;
    uint32_t tag = 0;
    double time = -1;
    float prev[2] = {}, cur[2] = {};

    // Repeated previews within the same 60 Hz step share one pair of samples.
    void Render(uintptr_t entity, uint32_t fingerprint, double stamp, bool moving,
                const float* position, float alpha, float* result) {
        if (time != stamp || entity != id || fingerprint != tag) {
            const float dx = position[0] - cur[0], dy = position[1] - cur[1];
            // Reset after a missing sample, a teleport or a change of player.
            const bool reset = !moving || entity != id || fingerprint != tag ||
                               stamp - time > 0.025 || dx * dx + dy * dy > 32.f * 32.f;
            for (int a = 0; a < 2; ++a) {
                prev[a] = reset ? position[a] : cur[a];
                cur[a] = position[a];
            }
            id = entity;
            tag = fingerprint;
            time = stamp;
        }
        for (int a = 0; a < 2; ++a)
            result[a] = Mix(prev[a], cur[a], alpha);
    }
};

} // namespace sampled
