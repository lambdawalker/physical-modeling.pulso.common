// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace pm::dsp {

// Foundry and Madera pre-multiply c,s by natural decay. grip is an
// additional amplitude multiplier. An impact enters along the velocity axis.
struct Resonator {
    double x = 0, v = 0, c = 0, s = 0, drive = 0;

    double step(double force, double grip) noexcept {
        v += drive * force;
        const double next = c*x + s*v;
        v = grip * (c*v - s*x);
        return x = next * grip;
    }
};

// Dedicated noise generator so rendering extra samples cannot move the next
// gesture's random sequence. Hardness and position are normalized to [0,1].
struct ContactBand {
    Resonator mode;
    double level = 0, decay = 0;
    unsigned remaining = 0;
    std::uint32_t seed = 0;

    void start(double rate, double amplitude, double hardness, double position) noexcept {
        const double f = std::min(.35, (6200 + 2900*hardness) / rate);
        const double loss = std::exp(-14500 / rate);
        const double angle = 2 * std::numbers::pi * f;
        mode = {0, 0, loss*std::cos(angle), loss*std::sin(angle), std::sqrt(6*(1-loss*loss))};
        seed = 0x93f52a7u + std::uint32_t(position*65535) + std::uint32_t(hardness*1048576);
        remaining = unsigned(rate * .042);
        level = amplitude * hardness * hardness / .5184;
        decay = std::exp(-1 / (rate * .007));
    }

    double tick() noexcept {
        if (!remaining) return 0;
        --remaining;
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        level *= decay;
        return level * mode.step(double(seed) / 2147483648. - 1., 1.);
    }
};

// Quadrature state for membrane models. Natural loss is applied separately
// from rotation. Keep the two original pitch and bandwidth policies explicit.
struct ModeState {
    double x = 0, y = 0, hz = 0, c = 1, s = 0, loss = 1, rotation = 0, sensitivity = 0;

protected:
    void coefficients(double f, double angle, double t60, double rate) noexcept {
        hz = f;
        rotation = angle;
        loss = std::exp(-6.907755 / (std::max(.009, t60) * rate));
        c = std::cos(rotation);
        s = std::sin(rotation);
    }

    double rotate(double pressure, double a) noexcept {
        const double dc = 1 - .5*a*a, ds = a*(1. - a*a/6.);
        const double cs = c*dc - s*ds, sn = s*dc + c*ds;
        const double attenuation = loss * std::max(0., 1. - pressure*sensitivity);
        const double next = x*cs - y*sn;
        y = (y*cs + x*sn) * attenuation;
        return x = next * attenuation;
    }
};

// Caller sets sensitivity and band-limits its own excitation (Cuero).
struct MembraneMode : ModeState {
    void tune(double f, double t60, double rate) noexcept {
        coefficients(f, 2 * std::numbers::pi * f / rate, t60, rate);
    }
    double tick(double pressure, double bend) noexcept {
        return rotate(pressure, rotation * bend);
    }
};

// A separate policy for Dueto. High modes are discarded above the cutoff
// and hand sensitivity is specified per second at the point of tuning.
struct BoundedMembraneMode : ModeState {
    void tune(double f, double t60, double rate, double hand) noexcept {
        coefficients(f, 2 * std::numbers::pi * std::min(.485, f/rate), t60, rate);
        sensitivity = hand / rate;
        if (f >= .485 * rate) x = y = 0;
    }
    double tick(double pressure, double bend) noexcept {
        return rotate(pressure, std::min(.40, rotation * bend));
    }
};

} // namespace pm::dsp
