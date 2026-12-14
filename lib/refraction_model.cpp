#include "refraction_model.h"
#include <cmath>
#include <numbers>
#include <algorithm>

using namespace std;

CalculatedResult RefractionModelWithoutCurvature::calculate(double h_a, double h_s, double R) {
    const double dh = h_a - h_s;

    const double d = std::sqrt(R * R - dh * dh);
    const double psi_d = std::asin(dh / R);

    return {d, psi_d, psi_d};
}

ReverseResult RefractionModel::reverse(double h_a, double psi_d, double R) {
    // Section 3, p. 62. Heights and ranges are in metres.
    constexpr double min_height = -500.0;
    constexpr double max_height = 15000.0;
    constexpr double max_range = 1000000.0;
    constexpr double half_pi = 1.57079632679489661923;
    constexpr double angle_tolerance = 1e-10; // radians

    // Forward models can reject equal heights, the opposite altitude
    // ordering, or a path beyond the grazing limit.
    auto evaluate = [&](double h_s, CalculatedResult& ray) {
        ray = calculate(h_a, h_s, R);
        return std::isfinite(ray.psi_d) && std::isfinite(ray.d);
    };

    ReverseResult result{};
    auto solve = [&](int direction) {
        double inner = h_a;
        double outer = direction < 0 ? std::max(min_height, h_a - R)
                                     : std::min(max_height, h_a + R);
        // Test both endpoints explicitly, including vertical rays.
        double h_s = outer;
        for (int i = 0; i < 64; ++i) {
            CalculatedResult ray{};
            if (evaluate(h_s, ray)) {
                const double error = ray.psi_d - psi_d;
                if (std::abs(error) <= angle_tolerance) {
                    result = {h_s, ray.d, ray.psi_g};
                    return true;
                }
                // Signed depression decreases with increasing altitude.
                if (direction * error > 0)
                    inner = h_s;
                else
                    outer = h_s;
            } else if (h_s != outer) {
                // On the direct branch, the missing grazing rays lie
                // on the side closest to equal heights.
                inner = h_s;
            }

            if (inner == outer)
                break;
            h_s = (inner + outer) / 2;
            if (i > 0 && (h_s == inner || h_s == outer))
                break;
        }
        return false;
    };

    // Curvature allows positive depression even when h_s is above h_a.
    const int first = psi_d < 0 ? 1 : -1;
    if (solve(first) || solve(-first))
        return result;
}

CalculatedResult RefractionModelWithCurvature::calculate(double h_a, double h_s, double R) {
    double k = K(h_a, h_s, R);
    double sin_psi_d = (h_a - h_s) / R * (1.0 - (h_a - h_s) / (2.0 * (k * R_e + h_a)))
                       + R / (2.0 * (k * R_e + h_a));
    double sin_psi_g = (h_a - h_s) / R * (1.0 + (h_a - h_s) / (2.0 * (k * R_e + h_s)))
                       - R / (2.0 * (k * R_e + h_s));
    double psi_d = asin(sin_psi_d);
    double psi_g = asin(sin_psi_g);
    CalculatedResult answer;
    answer.d = (k * R_e + h_s) * (psi_d - psi_g);
    answer.psi_d = psi_d;
    answer.psi_g = psi_g;
    return answer;
}

double RefractionModelK43::K(double h_a, double h_s, double R) {
    return 4.0 / 3.0;
}

double RefractionModelK1::K(double h_a, double h_s, double R) {
    return 1.0;
}


double RefractionModelAnalyticalAverageK::K(double h_a, double h_s, double R) {
    if (abs(h_a -h_s) < pow(10, -3)) return 1.0;
    
    // Get values from atmosphere model
    double N_s = atmosphere.N_s();
    double H_b = atmosphere.H();
    // Get angle from simpler 4/3 model
    RefractionModelK43 simple_model;
    double psi_g = simple_model.calculate(h_a, h_s,  R).psi_d;

    // Calculate, 2.38
    double part_1 = pow(10, -6) * N_s * cos(psi_g) * R_e / H_b;
    double part_2 = (exp((h_a - h_s) / H_b) - part_1) / (1 - part_1);
    double part_3 = std::log(part_2);
    double part_4 = H_b / (h_a - h_s) * part_3;

    return part_4;
}

double RefractionModelAnalyticalAverageP::K(double h_a, double h_s, double R) {
    if (abs(h_a - h_s) < pow(10, -3)) return 1.0;

    // Get values from atmosphere model
    double N_s = atmosphere.N_s();
    double H_b = atmosphere.H();
    // Get angle from simpler 4/3 model
    RefractionModelK43 simple_model;
    double psi_g = simple_model.calculate(h_a, h_s,  R).psi_d;

    // Calculate, 2.40
    double part_1 = exp((h_a - h_s) / H_b) - 1;
    double part_2 = ((h_a - h_s) / H_b) / part_1;
    double part_3 = pow(10, -6) * N_s * cos(psi_g) * R_e / H_b;
    double part_4 = 1 - part_3 * part_2;
    double part_5 = 1 / part_4;

    return part_5;
}

double RefractionModelComputationalAverageK::K(double h_a, double h_s, double R) {
    // Гарантируем, что интегрируем от меньшей высоты к большей
    double h_start = min(h_a, h_s);
    double h_end = max(h_a, h_s);
    if (abs(h_a - h_s) < pow(10, -3)) return 1.0;

    double Integral = 0.0;
    int steps_num = min(1000, int(abs(h_s - h_a) / 1.0));
    double delta_h = (h_end - h_start) / steps_num;
    double h = h_start;
    RefractionModelK43 simple_model;
    double psi_0 = simple_model.calculate(h_a, h_s, R).psi_d;
    for (int i = 0; i < steps_num; ++i) {
        double derivative = pow(10, -6) * (atmosphere.N_h(h + 0.5 * delta_h) - atmosphere.N_h(h - 0.5 * delta_h)) / delta_h;
        double p = - (1 + pow(10, -6) * atmosphere.N_h(h)) / cos(psi_0) / derivative;
        //double part = R_e * cos(psi_0) / (1 + pow(10, -6) * atmosphere.N_h(h)) * derivative;
        //Integral += 1 / (1 + part) * delta_h;
        Integral += 1 / (1 - R_e / p) * delta_h;
        h += delta_h;
    }
    double k_avg = Integral / (h_end - h_start);
    return k_avg;
}

double RefractionModelComputationalAverageP::K(double h_a, double h_s, double R) {
    double h_start = min(h_a, h_s);
    double h_end = max(h_a, h_s);
    if (abs(h_a - h_s) < pow(10, -3)) return 1.0;

    double Integral = 0.0;
    int steps_num = min(1000, int(abs(h_s - h_a) / 1.0));
    double delta_h = (h_end - h_start) / steps_num;
    double h = h_start;
    
    RefractionModelK43 simple_model;
    double psi_0 = simple_model.calculate(h_a, h_s, R).psi_d;

    for (int i = 0; i < steps_num; ++i) {
        double derivative = pow(10, -6) * (atmosphere.N_h(h + 0.5 * delta_h) - atmosphere.N_h(h - 0.5 * delta_h)) / delta_h;
        
        // Считаем ro (радиус кривизны) по формуле 2.33
        double ro = -(1 + pow(10,-6) * atmosphere.N_h(h)) / cos(psi_0) / derivative;
        Integral += ro * delta_h;
        h += delta_h;
    }
    
    // Усредняем - находим  ro_avg
    double ro_avg = Integral / (h_end - h_start);
    //Считаем k_avg
    double k_avg = 1 / (1 - R_e / ro_avg);
    return k_avg;
}
