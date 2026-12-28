#pragma once
#include <cstdint>
#include <algorithm>
#include <array>

namespace santos {
using Ms = std::uint64_t;
constexpr int initialMinutes = 120;
constexpr int maxMinutes = 999;
// Older builds stored the last interval, including their stock 30/15 minute values.
// Explicit defaults take precedence, even if a user picks one of those old values.
inline int savedInterval(int saved, int legacy, int stock) {
    if (saved >= 1 && saved <= maxMinutes) return saved;
    return legacy != stock && legacy >= 1 && legacy <= maxMinutes ? legacy : initialMinutes;
}
struct Timer {
    int minutes = initialMinutes, defaultMinutes = initialMinutes;
    bool enabled = true;
    Ms left = 0, deadline = 0;
    Ms duration() const { return Ms(minutes) * 60000; }
    bool canAdd(int extra) const { return extra > 0 && extra <= maxMinutes - minutes; }
    // Extend the deadline as well as the repeating interval, preserving elapsed time.
    void addMinutes(int extra) {
        if (!canAdd(extra)) return;
        minutes += extra;
        left += Ms(extra) * 60000;
        deadline += Ms(extra) * 60000;
    }
    void reset(Ms now) {
        left = duration();
        deadline = now + left;
    }
    int seconds() const { return int((left + 999) / 1000); }
    double fractionLeft() const { return enabled ? double(left)/duration() : 0.; }
    int percentLeft() const {
        // Match the countdown's rounding so a live timer never reads 0%.
        return enabled ? int((100*left + duration()-1)/duration()) : 0;
    }
};
struct Session {
    enum class State { Ready, Running, Paused };
    State state = State::Ready;
    std::array<Timer, 2> timers{};

    Session() { reset(); }
    bool running() const { return state == State::Running; }
    bool any() const { return timers[0].enabled || timers[1].enabled; }
    void reset() {
        state = State::Ready;
        for (auto& t : timers) {
            t.minutes = t.defaultMinutes;
            t.reset(0);
        }
    }
    void setMinutes(int i, int m, Ms now) {
        Timer& t = timers[i];
        m = std::clamp(m, 1, maxMinutes);
        if (m == t.minutes) return;
        t.minutes = m;
        t.reset(now);
    }
    void toggle(int i, Ms now) {
        Timer& t = timers[i];
        t.enabled = !t.enabled;
        t.reset(now);
        if (!any()) state = State::Ready;
    }
    // Use monotonic elapsed time. A delayed tick or waking PC should produce
    // a single reminder, then resume on the original schedule.
    int tick(Ms now) {
        int mask = 0;
        if (!running()) return 0;
        for (int i = 0; i < 2; ++i) {
            Timer& t = timers[i];
            if (!t.enabled) continue;
            if (now >= t.deadline) {
                mask |= 1 << i;
                t.deadline = now + t.duration() - ((now - t.deadline) % t.duration());
            }
            t.left = t.deadline - now;
        }
        return mask;
    }
    int playPause(Ms now) {
        if (!any()) return 0;
        if (running()) {
            int due = tick(now);
            state = State::Paused;
            return due;
        }
        for (auto& t : timers) t.deadline = now + t.left;
        state = State::Running;
        return 0;
    }
};
}
