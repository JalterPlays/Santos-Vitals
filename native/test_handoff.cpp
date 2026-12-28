#include "handoff.hpp"
#include <cassert>
using namespace santos;
using namespace santos::update;
int main(){
    Session original;
    Ms start=60000;
    original.playPause(start);
    original.tick(start+2000);
    original.log(1,start+2000);
    original.snooze(2,10,start+2000);
    auto restored=[&](Ms now){
        std::wistringstream args(snapshot(original));
        Session next;
        assert(restoreSnapshot(args,next,now));
        return next;
    };
    auto next=restored(start+3500);
    assert(next.running() && next.consumed==original.consumed);
    assert(next.timeInCity(start+4200)==4200);
    assert(next.timers[1].snoozed && next.timers[1].span==130*minute);
    assert(next.timers[0].left==120*minute-1500);
    assert(next.timers[1].left==130*minute-3500);
    original.playPause(start+5000);
    next=restored(start+20000);
    assert(next.state==Session::State::Paused && next.timeInCity(start+50000)==5000);
    assert(next.timers[1].left==130*minute-5000 && next.consumed[0]==1);
    original.reset();
    next=restored(start+5000);
    assert(!next.active()&&!next.timers[1].snoozed && next.consumed[0]==0);
    std::wistringstream legacy(L"1 67000 90000");
    assert(restoreSnapshot(legacy,next,start));
    assert(next.timers[0].left==7000 && next.timers[1].left==30000);
    assert(next.running() && next.timeInCity(start+2000)==2000);
    for(auto test:{L"2 5",L"3 3 3",L"1 5 6 other",L"2 1 2 2 3 4 5 6 7 8",
                   L"2 7 8 2 0 0 0 0 0 0 0 0 0 0",L"2 7 8 2 0 0 1 1 0 0 1 1 0 0 trailing"}){
        std::wistringstream bad(test);
        assert(!restoreSnapshot(bad,next,start));
        assert(next.running() && next.timers[0].left==7000);
    }
}
