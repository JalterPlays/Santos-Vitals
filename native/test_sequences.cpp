#include <cassert>
#include <random>
#include "handoff.hpp"
using namespace santos;
// A deterministic sequence exercises corner cases across commands and update restarts.
int main(){
 std::mt19937 gen(17);
 Session s;
 Ms now=6000000;
 for(int k=0;k<300000;k++){
   now+=gen()%245000;
   s.tick(now);
   int i=gen()%2;
   switch(gen()%12){
    case 0:s.adjust(i,-1,now);break;
    case 1:s.adjust(i,1,now);break;
    case 2:s.adjust(i,5,now);break;
    case 3:s.adjust(i,10,now);break;
    case 4:s.playPause(now);break;
    case 5:s.setMinutes(i,int(gen()%1007),now);break;
    case 6:s.toggle(i,now);break;
    case 7:s.snooze(s.snoozeTarget(now),5,now);break;
    case 8:s.snooze((gen()%3)+1,10,now);break;
    case 9:s.log(gen()%3+1,now);break;
    case 10:if(gen()%4==1)s.reset();break;
    case 11:{
      std::wistringstream args(update::snapshot(s));
      Session next;
      for(int j=0;j<2;j++){
          next.setMinutes(j,s.timers[j].minutes,now);
          next.timers[j].enabled=s.timers[j].enabled;
      }
      assert(update::restoreSnapshot(args,next,now));
      for(int j=0;j<2;j++)assert(next.timers[j].left==s.timers[j].left);
      assert(next.timeInCity(now)==s.timeInCity(now));
      assert(next.consumed==s.consumed);
      s=next;
    }
   }
   for(const auto& t:s.timers){
     assert(t.minutes>0&&t.minutes<=999);
     assert(t.left>0&&t.left<=t.span&&t.span<=maxCycle);
     assert(t.percentLeft()<=100&&t.percentLeft()>=0);
     assert(t.fractionLeft()<=1&&t.fractionLeft()>=0);
     assert(!s.running()||!t.enabled||t.deadline==now+t.left);
   }
 }
}
