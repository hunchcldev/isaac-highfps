// Standalone C++17 test. Run with assertions enabled.
#include "../src/sampled_motion.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main() {
    constexpr double step = 1.0 / 60;
    for (int hz : {120, 144, 165}) {
        sampled::Player player;
        double next = 0;
        int tick = -1;
        float pos[2] = {}, out[2];
        for (int frame = 0; frame < 5 * hz; ++frame) {
            const double now = double(frame) / hz;
            if (now >= next) {
                ++tick;
                next += step;
                pos[0] = tick * 3.f;
                pos[1] = tick * -4.f;
            }
            const float phase = sampled::Phase(now, next - step, step);
            player.Render(1, 0, next - step, true, pos, phase, out);
            if (tick < 1) continue;
            const double elapsed = now / step - 1;
            assert(std::fabs(out[0] - elapsed * 3) < 0.0002);
            assert(std::fabs(out[1] + elapsed * 4) < 0.0002);
        }
        std::printf("%d Hz OK\n", hz);
    }
    sampled::Player player;
    float pos[2] = {}, out[2];
    player.Render(1, 0, 0, true, pos, 0, out);
    pos[1] = 4;
    player.Render(1, 0, step, true, pos, .5f, out);
    assert(out[1] == 2 && out[0] == 0);
    pos[1] = 0;
    player.Render(1, 0, 2 * step, true, pos, .75f, out);
    assert(out[1] == 1);
    pos[0] = 100;
    player.Render(1, 0, 3 * step, true, pos, 0, out);
    assert(out[0] == 100);
    pos[0] = 101;
    player.Render(2, 0, 4 * step, true, pos, 0, out);
    assert(out[0] == 101);
    pos[0] = 102;
    player.Render(2, 0, 5 * step, false, pos, 0, out);
    assert(out[0] == 102);
    assert(sampled::Phase(-1, 0, step) == 0 && sampled::Phase(1, 0, step) == 1);
}
