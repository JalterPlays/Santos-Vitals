#pragma once
#include "release.hpp"
#include "timer.hpp"
#include <atomic>
#include <memory>
#include <windows.h>

namespace santos::update {
enum class Stage {
    Checking, Downloading, Verifying, Ready, Current, Unavailable, Offline,
    RateLimit, InvalidRelease, VerificationFailed, SetupFailed, RolledBack, RestoreFailed
};

struct Job {
    explicit Job(bool onLaunch):automatic(onLaunch){}
    const bool automatic;
    std::atomic<Stage> stage{Stage::Checking};
    std::optional<Release> release;
    std::string bytes;
};

void fetch(Job& job) noexcept;
bool matches(const Release& release, const std::string& bytes);
Stage install(const Job& job, const Session& session, WORD show);
struct Handoff {
    HANDLE ready=nullptr;
    HANDLE proceed=nullptr;
    bool load(const wchar_t* args, Session& session);
    bool confirm();
    ~Handoff();
};
}
