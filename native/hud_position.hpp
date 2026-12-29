#pragma once
#include <algorithm>
#include <cmath>
#include <string>

namespace santos {
// Measure each offset in the space the HUD can travel. A HUD placed at
// the edge stays there when its size, DPI or monitor resolution changes.
struct HudAxis {
    int origin, extent, size;
    int travel() const { return std::max(0,extent-size); }
    int place(double fraction) const {
        return origin+int(std::lround(std::clamp(fraction,0.,1.)*travel()));
    }
    double offset(int pixel) const {
        return travel() ? std::clamp((pixel-double(origin))/travel(),0.,1.) : 0.;
    }
    int drag(int cursor,double grip) const {
        return std::clamp(cursor-int(std::lround(grip*size)),origin,origin+travel());
    }
};

struct HudPosition {
    std::wstring display;
    double x=0, y=0;
    bool custom() const { return !display.empty(); }
};
}
