#include "../lib/angle_analyt_calculator.h"
#include "../lib/angle_comp_calculator.h"
#include "../lib/seg_atm_model.h"
#include <boost/test/unit_test.hpp>
#include <cmath>
#include <memory>

namespace tt = boost::test_tools;

BOOST_AUTO_TEST_SUITE(test_angle_analytical_calculator)

BOOST_AUTO_TEST_CASE(integral_zero_height_diff) {
  double N_s = 313.0;
  double h_s = 0.0;
  double H = 8000.0;

  ExpAtmModel model(N_s, h_s, H);
  AngleAnalyticalCalculator calc(model);

  double result = calc.integral_hs_ha(h_s, h_s);

  BOOST_TEST(result == 0.0, tt::tolerance(1e-9));
}

BOOST_AUTO_TEST_CASE(integral_negative_for_positive_height) {
  double N_s = 313.0;
  double h_s = 0.0;
  double H = 8000.0;

  ExpAtmModel model(N_s, h_s, H);
  AngleAnalyticalCalculator calc(model);

  double result = calc.integral_hs_ha(h_s, 10000.0);

  BOOST_TEST(result < 0.0);
}

BOOST_AUTO_TEST_CASE(integral_exact_value_check) {
  double N_s = 313.0;
  double h_s = 0.0;
  double H = 8000.0;
  double h_a = 1000.0;

  ExpAtmModel model(N_s, h_s, H);
  AngleAnalyticalCalculator calc(model);

  double result = calc.integral_hs_ha(h_s, h_a);

  double n_hs = 1.0 + N_s * 1e-6;
  double n_ha = 1.0 + N_s * std::exp(-(h_a - h_s) / H) * 1e-6;
  double expected = std::log(n_ha / n_hs);

  BOOST_TEST(result == expected, tt::tolerance(1e-9));
}

BOOST_AUTO_TEST_CASE(integral_dependency_on_H) {
  double N_s = 313.0;
  double h_s = 0.0;
  double h_a = 5000.0;

  ExpAtmModel model_small(N_s, h_s, 7000.0);
  AngleAnalyticalCalculator calc_small_H(model_small);
  double res_small_H = calc_small_H.integral_hs_ha(h_s, h_a);

  ExpAtmModel model_large(N_s, h_s, 9000.0);
  AngleAnalyticalCalculator calc_large_H(model_large);
  double res_large_H = calc_large_H.integral_hs_ha(h_s, h_a);

  BOOST_TEST(std::abs(res_small_H) > std::abs(res_large_H));
}

BOOST_AUTO_TEST_CASE(integral_nonzero_surface_height) {
  double N_s = 313.0;
  double h_s = 1000.0;
  double H = 8000.0;
  double h_a = 5000.0;

  ExpAtmModel model(N_s, h_s, H);
  AngleAnalyticalCalculator calc(model);

  double result = calc.integral_hs_ha(h_s, h_a);

  double n_hs = 1.0 + N_s * std::exp(-(h_s - h_s) / H) * 1e-6;
  double n_ha = 1.0 + N_s * std::exp(-(h_a - h_s) / H) * 1e-6;
  double expected = std::log(n_ha / n_hs);

  BOOST_TEST(result == expected, tt::tolerance(1e-9));
}

BOOST_AUTO_TEST_CASE(analytical_vs_computational_same_model) {
  double N_s = 313.0;
  double h_s = 0.0;
  double H = 8000.0;
  double h_a = 15000.0;

  ExpAtmModel exp_model(N_s, h_s, H);
  AngleAnalyticalCalculator calc_analyt(exp_model);
  double integral_analyt = calc_analyt.integral_hs_ha(h_s, h_a);

  auto exp_model_shared = std::make_shared<const ExpAtmModel>(N_s, h_s, H);
  AngleComputationalCalculator calc_comp(exp_model_shared);
  double integral_comp = calc_comp.integral_hs_ha(h_s, h_a);

  BOOST_TEST(std::abs(integral_analyt - integral_comp) < 1e-12);
}

BOOST_AUTO_TEST_CASE(analytical_vs_computational_different_models) {
  double N_s = 313.0;
  double h_s = 0.0;
  double H = 8000.0;
  double h_a = 10000.0;

  ExpAtmModel exp_model(N_s, h_s, H);
  AngleAnalyticalCalculator calc_analyt(exp_model);
  double integral_analyt = calc_analyt.integral_hs_ha(h_s, h_a);

  auto seg_model = std::make_shared<const SegAtmModel>(N_s, h_s);
  AngleComputationalCalculator calc_comp(seg_model);
  double integral_comp = calc_comp.integral_hs_ha(h_s, h_a);

  BOOST_TEST(integral_analyt < 0.0);
  BOOST_TEST(integral_comp < 0.0);

  double relative_diff =
      std::abs(integral_analyt - integral_comp) / std::abs(integral_analyt);
  BOOST_TEST(relative_diff < 0.10);
}

BOOST_AUTO_TEST_CASE(psi_d_comparison_analytical_vs_computational) {
  double N_s = 313.0;
  double h_s = 0.0;
  double H = 8000.0;
  double h_a = 5000.0;
  double psi_g_deg = 5.0;
  double psi_g_rad = psi_g_deg * M_PI / 180.0;

  ExpAtmModel exp_model(N_s, h_s, H);
  AngleAnalyticalCalculator calc_analyt(exp_model);
  double psi_d_analyt =
      calc_analyt.calculate_d_and_psi_d(psi_g_rad, h_s, h_a).psi_d;

  auto exp_model_shared = std::make_shared<const ExpAtmModel>(N_s, h_s, H);
  AngleComputationalCalculator calc_comp(exp_model_shared);
  double psi_d_comp =
      calc_comp.calculate_d_and_psi_d(psi_g_rad, h_s, h_a).psi_d;

  BOOST_TEST(std::abs(psi_d_analyt - psi_d_comp) < 1e-6);
}

BOOST_AUTO_TEST_SUITE_END()