#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace santos {
using Ms = std::uint64_t;
constexpr int initialMinutes = 120;
constexpr int maxMinutes = 999;
constexpr Ms minute = 60000;
constexpr Ms maxCycle = 24*60*minute;

// Old versions included their factory intervals in the settings file.
inline int savedInterval(int saved, int legacy, int stock) {
    if (saved >= 1 && saved <= maxMinutes) return saved;
    return legacy != stock && legacy >= 1 && legacy <= maxMinutes ? legacy : initialMinutes;
}

struct Timer {
    int minutes = initialMinutes, defaultMinutes = initialMinutes;
    bool enabled = true, snoozed = false;
    // span can differ from the repeating interval for one snoozed countdown.
    Ms left = 0, deadline = 0, span = 0, recentUntil = 0;
    Ms duration() const { return Ms(minutes) * minute; }
    bool canAdd(int extra) const {
        return extra > 0 && extra <= maxMinutes-minutes && span+Ms(extra)*minute<=maxCycle;
    }
    void addMinutes(int extra) {
        if (!canAdd(extra)) return;
        minutes += extra;
        span += Ms(extra)*minute;
        left += Ms(extra)*minute;
        deadline += Ms(extra)*minute;
    }
    void reset(Ms now) {
        left = span = duration();
        deadline = now + left;
        snoozed = false;
        recentUntil = 0;
    }
    void due(Ms now, Ms late = 0) {
        reset(now);
        left -= late % duration();
        deadline = now + left;
        recentUntil = now + minute;
    }
    int seconds() const { return int((left + 999) / 1000); }
    double fractionLeft() const { return enabled && span ? std::min(1., double(left)/span) : 0.; }
    int percentLeft() const {
        return enabled && span ? int((100*left + span-1)/span) : 0;
    }
    // The final quarter smoothly shifts to red. Only the final tenth pulses.
    double warning() const { return enabled ? std::clamp(1.25 - 5.*fractionLeft(),0.,1.) : 0.; }
    bool low() const { return enabled && span && left*10<=span; }
};

struct Session {
    enum class State { Ready, Running, Paused };
    State state = State::Ready;
    std::array<Timer, 2> timers{};
    Ms elapsed = 0, activeSince = 0;
    std::array<unsigned, 2> consumed{};

    Session() { reset(); }
    bool running() const { return state == State::Running; }
    bool active() const { return state != State::Ready; }
    int enabledMask() const { return (timers[0].enabled ? 1 : 0) | (timers[1].enabled ? 2 : 0); }
    bool any() const { return enabledMask()!=0; }
    Ms timeInCity(Ms now) const {
        return elapsed + (running() && now>=activeSince ? now-activeSince : 0);
    }
    void clearStats() { elapsed=activeSince=0; consumed={}; }
    void reset() {
        state = State::Ready;
        clearStats();
        for (auto& t : timers) {
            t.minutes = t.defaultMinutes;
            t.reset(0);
        }
    }
    // Typing a replacement interval deliberately starts a fresh countdown.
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
        if (!any()) { state = State::Ready; clearStats(); }
    }
    // A late tick (including wake from sleep) fires once, then catches up.
    int tick(Ms now) {
        if (!running()) return 0;
        int mask = 0;
        for (int i=0; i<2; ++i) {
            Timer& t = timers[i];
            if (!t.enabled) continue;
            if (now >= t.deadline) {
                mask |= 1 << i;
                t.due(now, now-t.deadline);
            } else t.left = t.deadline-now;
        }
        return mask;
    }
    int playPause(Ms now) {
        if (!any()) return 0;
        if (running()) {
            int due = tick(now);
            elapsed = timeInCity(now);
            state = State::Paused;
            return due;
        }
        for (auto& t : timers) t.deadline = now + t.left;
        activeSince = now;
        state = State::Running;
        return 0;
    }
    // Every step button preserves elapsed progress, including the +/- 1 controls.
    int adjust(int i, int delta, Ms now) {
        int mask=tick(now);
        Timer& t=timers[i];
        if (delta>0) t.addMinutes(delta);
        else if (delta<0 && t.minutes+delta>=1) {
            const Ms amount=Ms(-delta)*minute;
            t.minutes+=delta;
            if (t.left>amount) {
                t.left-=amount; t.span-=amount; t.deadline=now+t.left;
            } else if (running() && t.enabled) {
                t.due(now); mask|=1<<i;
            } else {
                // Never fire while paused. A now-overdue timer fires on resume.
                t.span=t.duration(); t.left=1; t.deadline=now+1;
            }
        }
        return mask;
    }
    int log(int mask, Ms now) {
        mask=active() ? (mask & enabledMask()) : 0;
        for(int i=0;i<2;++i) if(mask&(1<<i)) {
            timers[i].reset(now);
            ++consumed[i];
        }
        return mask;
    }
    // For global shortcuts, prefer an alert from the past minute, then the
    // nearest upcoming deadline. Ties (including combined alerts) target both.
    int snoozeTarget(Ms now) const {
        if(!active()) return 0;
        int recent=0, next=0;
        Ms shortest=UINT64_MAX;
        for(int i=0;i<2;i++){
            const auto& t=timers[i];
            if(!t.enabled)continue;
            if(now<t.recentUntil)recent|=1<<i;
            if(t.left<shortest){shortest=t.left;next=0;}
            if(t.left==shortest)next|=1<<i;
        }
        return recent?recent:next;
    }
    int snooze(int mask, int mins, Ms now) {
        if(!active() || (mins!=5 && mins!=10))return 0;
        mask&=enabledMask();
        const Ms delay=Ms(mins)*minute;
        for(int i=0;i<2;++i) if(mask&(1<<i)) {
            auto& t=timers[i];
            if(now<t.recentUntil) t.span=t.left=delay;
            else{
                if(t.span+delay>maxCycle){mask&=~(1<<i);continue;}
                t.left+=delay; t.span+=delay;
            }
            t.snoozed=true; t.recentUntil=0; t.deadline=now+t.left;
        }
        return mask;
    }
};
}
