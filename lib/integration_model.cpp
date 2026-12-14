#include "integration_model.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
constexpr double half_pi = 1.57079632679489661923;
constexpr double range_tolerance = 0.01;  // metres
constexpr double delta_psi_g = 1e-5;     // radians, (2.51)
constexpr double mu = 1.0;              // Newton damping, (2.54)

template<class F>
double gauss2(const F& f, double a, double b) {
    const double half = (b - a) / 2;
    const double mid = a + half;
    const double offset = half / std::sqrt(3.0);
    return half * (f(mid - offset) + f(mid + offset));
}

template<class F>
double integrate(const F& f, double a, double b, double whole,
                 double tolerance, int depth) {
    const double mid = (a + b) / 2;
    const double left = gauss2(f, a, mid);
    const double right = gauss2(f, mid, b);
    const double sum = left + right;
    if (!std::isfinite(sum) || std::abs(sum - whole) <= tolerance)
        return sum;
    if (depth == 0)
        throw std::runtime_error("Slant-range quadrature did not converge");
    return integrate(f, a, mid, left, tolerance / 2, depth - 1)
           + integrate(f, mid, b, right, tolerance / 2, depth - 1);
}
} // namespace

CalculatedResult RefractionModelIterativeIntegration::calculate(
    double h_a, double h_s, double R) {
    if (h_a < h_s) {
        const auto result = calculate(h_s, h_a, R);

        return {
            result.d,
            -result.psi_g,
            -result.psi_d
        };
    }

    const double dh = h_a - h_s;
    const double r_s = R_e + h_s;
    if (!std::isfinite(dh) || !std::isfinite(r_s) || !std::isfinite(R) ||
        r_s <= 0 || dh <= 0 || R < dh)
        throw std::invalid_argument("Expected h_a > h_s, R_e + h_s > 0 and R >= h_a - h_s");

    const auto result_at = [&](double psi_g) -> CalculatedResult {
        const auto ray = angle_calculator.calculate_d_and_psi_d(psi_g, h_s, h_a);
        if (!std::isfinite(ray.d) || !std::isfinite(ray.psi_d))
            throw std::domain_error("Angle calculator returned a non-finite ray");
        return {ray.d, ray.psi_d, psi_g};
    };
    if (R == dh)
        return result_at(half_pi);

    const auto slant_range = [&](double psi_g) {
        const double log_cos = std::log1p(-2 * std::pow(std::sin(psi_g / 2), 2));
        // h = h_s + dh*t^2 removes the integrable grazing-endpoint singularity.
        const auto integrand = [&](double t) {
            const double z = dh * t * t;
            const double I = angle_calculator.integral_hs_ha(h_s, h_s + z);
            if (!std::isfinite(I))
                throw std::domain_error("Non-finite refractive-index integral");
            const double log_G = -std::log1p(z / r_s) - I;  // (2.49)
            const double sin2 = -std::expm1(2 * (log_G + log_cos));
            if (sin2 <= 0)
                return std::numeric_limits<double>::infinity();
            return 2 * dh * t / std::sqrt(sin2);           // (2.52)
        };
        // Resolve the narrow transition next to t=0 for nearly grazing rays.
        const double scale = std::sin(psi_g) * std::sqrt(r_s / dh);
        double a = 0;
        double b = scale > 0 ? std::min(1.0, scale) : 1.0;
        double range = 0;
        while (a < 1) {
            range += integrate(integrand, a, b, gauss2(integrand, a, b),
                               range_tolerance * std::sqrt(b - a) / 64, 28);
            if (!std::isfinite(range))
                return range;
            a = b;
            b = std::min(1.0, 2 * b);
        }
        return range;
    };

    double lo = 0;
    double hi = half_pi;
    const double k = 1.2;
    const double r_eff = k * R_e + h_s;
    //const double sin_g = dh / R - ((R - dh) / R) * ((R + dh) / (2 * r_eff));
    const double sin_g = dh / R * (1 + dh / (2 * r_eff)) - R / (2 * r_eff);
    double psi_g = std::asin(std::max(0.0, std::min(1.0, sin_g))); // (2.48)

    for (int i = 0; i < 10000; ++i) {
        const double epsilon = slant_range(psi_g) - R;
        if (std::abs(epsilon) <= range_tolerance)
            return result_at(psi_g);
        if (epsilon > 0)
            lo = psi_g;
        else
            hi = psi_g;

        // (2.53)-(2.54), using the actual angle spacing near the endpoints.
        const double psi_1 = std::max(0.0, psi_g - delta_psi_g / 2);
        const double psi_2 = std::min(half_pi, psi_g + delta_psi_g / 2);
        double next = (lo + hi) / 2;
        if (std::isfinite(epsilon)) {
            const double m = (slant_range(psi_2) - slant_range(psi_1)) / (psi_2 - psi_1);
            if (std::isfinite(m) && m < 0) {
                const double trial = psi_g - mu * epsilon / m;
                if (trial > lo && trial < hi)
                    next = trial;
            }
        }
        if (next == psi_g)
            break;

        psi_g = next;
    }
    throw std::domain_error("No converged direct ray for the requested slant range");
}
