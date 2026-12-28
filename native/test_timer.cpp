#include "timer.hpp"
#include <cassert>
using namespace santos;
int main(){
    Session s;
    auto& food = s.timers[0];
    auto& drink = s.timers[1];
    assert(food.seconds()==1800 && drink.seconds()==900);
    assert(food.fractionLeft()==1. && food.percentLeft()==100);
    assert(s.tick(1800001)==0);
    Ms start = 0x100000000ULL - 1000;
    s.playPause(start);
    assert(s.tick(start+899999)==0 && drink.seconds()==1);
    assert(drink.percentLeft()==1 && food.percentLeft()==51);
    assert(s.tick(start+900001)==2 && drink.seconds()==900);
    assert(drink.percentLeft()==100 && food.percentLeft()==50);
    assert(s.tick(start+1800000)==3);
    assert(s.tick(start+1800001)==0);
    assert(s.playPause(start+1850123)==0);
    assert(s.tick(start+20000000)==0 && drink.left==849877);
    s.playPause(start+20000000);
    assert(s.tick(start+20849876)==0);
    assert(s.tick(start+20849877)==2 && food.left==900000);
    s.toggle(1,start+20849877);
    assert(drink.fractionLeft()==0. && drink.percentLeft()==0);
    assert(s.tick(start+21749877)==1);
    s.toggle(0,0);
    s.playPause(0);
    assert(!s.running());
    s.toggle(1,0);
    s.setMinutes(1,-5,0);
    assert(drink.minutes==1);
    s.playPause(0);
    assert(s.tick(60*60000+25)==2 && drink.left==59975);
    assert(s.tick(61*60000)==2);
    s.setMinutes(1,1001,61*60000);
    assert(drink.minutes==999 && drink.seconds()==59940);
    assert(drink.percentLeft()==100 && drink.fractionLeft()==1.);
    s.toggle(0,61*60000);
    s.setMinutes(0,1,61*60000);
    assert(s.playPause(62*60000)==1);
    s.reset();
    assert(!s.running() && food.seconds()==60 && drink.seconds()==59940);
}
