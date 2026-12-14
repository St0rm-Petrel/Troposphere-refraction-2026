#include "refraction_model.h"
#include "integration_model.h"
#include "angle_analyt_calculator.h"
#include "angle_comp_calculator.h"
#include "exp_atm_model_descend.h"
#include "seg_atm_model.h"

#include <cmath>
#include <vector>

#if !defined(WIN32) && !defined(BOOST_TEST_DYN_LINK)
#define BOOST_TEST_DYN_LINK
#endif
#include <boost/test/unit_test.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/data/monomorphic.hpp>

namespace bdata = boost::unit_test::data;

namespace {

constexpr double N_s = 313.0;
constexpr double tolerance_m = 0.01;

void check_round_trip(RefractionModel& model, double h_a, double h_s, double R) {
    BOOST_TEST_CONTEXT("h_a = " << h_a << ", h_s = " << h_s << ", R = " << R) {
    const auto forward = model.calculate(h_a, h_s, R);
    BOOST_REQUIRE(std::isfinite(forward.psi_d));
    BOOST_REQUIRE(std::isfinite(forward.d));

    const auto reversed = model.reverse(h_a, forward.psi_d, R);
    // Absolute errors in metres also cover h_s == 0.
    BOOST_TEST(std::abs(reversed.h_s - h_s) <= tolerance_m);
    BOOST_TEST(std::abs(reversed.d - forward.d) <= tolerance_m);
  }
}

struct Scenario {
  double h_a;
  double h_s;
  double R;
};

constexpr Scenario common[] = {
    {1500, 0, 30000},
    {3000, 500, 100000},
    {9000, 1250, 50000},
};

struct ModelCase {
  const char* name;
  RefractionModel& model;
  std::vector<Scenario> extra;
  bool supports_equal_heights = true;
};

struct Models {
  ExpAtmModel15k exponential{N_s, 0};
  SegAtmModel segmented{N_s, 0};
  std::shared_ptr<AtmModel> shared_segmented = std::make_shared<SegAtmModel>(N_s, 0);
  AngleAnalyticalCalculator analytical{exponential};
  AngleComputationalCalculator computational{shared_segmented};

  RefractionModelWithoutCurvature flat;
  RefractionModelK1 k1;
  RefractionModelK43 k43;
  RefractionModelAnalyticalAverageK analytical_k{exponential};
  RefractionModelAnalyticalAverageP analytical_p{exponential};
  RefractionModelComputationalAverageK computational_k{segmented};
  RefractionModelComputationalAverageP computational_p{segmented};
  RefractionModelIterativeIntegration tracer_a{analytical};
  RefractionModelIterativeIntegration tracer_c{computational};
  RefractionModelIterativeIntegration iterative_a{analytical};
  RefractionModelIterativeIntegration iterative_c{computational};

  const std::vector<ModelCase> cases = {
      {"without_curvature", flat, {{500, 1500, 30000}, {1000, 1000, 30000}}},
      {"k1", k1, {{1000, 1100, 100000}}},
      {"k43", k43, {{500, 1500, 30000}}},
      {"analytical_average_k", analytical_k, {}},
      {"analytical_average_p", analytical_p, {}},
      {"computational_average_k", computational_k, {}},
      {"computational_average_p", computational_p, {}},
      {"tracer_analytical", tracer_a, {}},
      {"tracer_computational", tracer_c, {}},
      {"iterative_integration_analytical", iterative_a, {}},
      {"iterative_integration_computational", iterative_c, {}},
  };
};


} // namespace

BOOST_AUTO_TEST_SUITE(test_refraction_reverse)

BOOST_DATA_TEST_CASE_F(Models, round_trip, bdata::xrange(Models{}.cases.size()), index) {
  const auto& entry = cases[index];
  BOOST_TEST_CONTEXT("Model: " << entry.name) {
    for (const auto& s : common)
      check_round_trip(entry.model, s.h_a, s.h_s, s.R);
    for (const auto& s : entry.extra)
      check_round_trip(entry.model, s.h_a, s.h_s, s.R);
  }
}

BOOST_AUTO_TEST_SUITE_END()
