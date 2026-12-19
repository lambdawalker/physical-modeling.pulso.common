// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace pm::engines::strike {
// Smooth contact with a rim or edge. Use the same units for distance and
// projected reach. An impact centered on the rim has full overlap.
inline double edgeOverlap(double clearance, double reach) {
    if (reach <= 0.) return clearance <= 0. ? 1. : 0.;
    double t = std::clamp(1. - clearance / reach, 0., 1.);
    return t * t * (3. - 2. * t);
}

// Project the direction of one blow onto each mode's local surface motion.
struct Projection {
    double normal, tangent;
    explicit Projection(double angle) : normal(std::cos(angle)), tangent(std::sin(angle)) {}
    double operator()(double normalShape, double tangentShape) const {
        return normalShape * normal + tangentShape * tangent;
    }
};

// Integrate a half-sine over sample intervals, including the fractional last
// interval. Accumulate forces so overlapping strikes keep their own mode shapes.
// lateral(mode) gives the signed shear sensitivity of that polarization.
template<std::size_t Frames, std::size_t Modes, class Lateral>
void addPulse(double (&ring)[Frames][Modes], std::size_t cursor,
              const double (&coupling)[Modes], double samples, double impulse,
              double shear, Lateral lateral) {
    if (!(samples > 0.)) return;
    samples = std::min(samples, double(Frames));
    double start = 1.;
    for (std::size_t i = 0; i < samples; ++i) {
        double end = i + 1 >= samples ? -1. : std::cos(std::numbers::pi * (i + 1) / samples);
        double force = impulse * .5 * (start - end);
        auto& frame = ring[(cursor + i) % Frames];
        double slide = shear * .5 * (start + end);
        for (std::size_t j = 0; j < Modes; ++j)
            frame[j] += force * coupling[j] * (1. + slide * lateral(j));
        start = end;
    }
}
} // namespace pm::engines::strike
