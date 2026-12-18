// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>

namespace pm::dsp {
// A signed draw spans the legal portion of base +/- depth percent of the
// full control range. Trim the interval first to avoid a pileup at the stops.
constexpr double varied(double base,double low,double high,double depth,double draw){
    const double radius=(high-low)*std::clamp(depth,0.,100.)*.01;
    base=std::clamp(base,low,high);
    const double from=std::max(low,base-radius),to=std::min(high,base+radius);
    return std::clamp(from+(to-from)*(.5+.5*draw),from,to);
}
} // namespace pm::dsp
