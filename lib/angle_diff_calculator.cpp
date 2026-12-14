#include "angle_diff_calculator.h"
#include "seg_atm_model.h"
#include <cmath>

double Re = 6371000.0;
double dh = 100.0;

ReturnValue AngleDifferenceCalculator::calculate_d_and_psi_d(
    double psi_g, double h_s, double h_a) {

    ReturnValue result;

    auto cos_psi = [&](double h) {
        return std::cos(psi_g)
               * (Re + h_s) / (Re + h)
               * std::exp(-integral_hs_ha(h_s, h));
    };

    result.psi_d = std::acos(cos_psi(h_a));

    // (2.47)
    result.d = 0.0;

    double h = h_s;

    while (h < h_a) {
        const double step = std::min(dh, h_a - h);
        const double cospsi = cos_psi(h + step / 2.0);

        result.d += step * cospsi
                    / std::sqrt(1.0 - cospsi * cospsi);

        h += step;
    }

    return result;
}
