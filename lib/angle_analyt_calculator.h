#ifndef ANGLE_ANALYT_CALCULATOR
#define ANGLE_ANALYT_CALCULATOR

#include "angle_diff_calculator.h"
#include "exp_atm_model.h"
#include <memory>

class AngleAnalyticalCalculator : public AngleDifferenceCalculator {
public:
  AngleAnalyticalCalculator(ExpAtmModel model) : model_(model) {}

  double integral_hs_ha(double h_s, double h_a) override;

private:
  ExpAtmModel model_;
};
#endif // ANGLE_ANALYT_CALCULATOR