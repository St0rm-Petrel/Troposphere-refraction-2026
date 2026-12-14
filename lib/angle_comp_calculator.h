#ifndef ANGLE_COMP_CALCULATOR
#define ANGLE_COMP_CALCULATOR
#include "angle_diff_calculator.h"
#include "atm_model.h"
#include <memory>

class AngleComputationalCalculator : public AngleDifferenceCalculator {
public:
  explicit AngleComputationalCalculator(std::shared_ptr<const AtmModel> model)
      : model_(std::move(model)) {}

  double integral_hs_ha(double h_s, double h_a) override;

private:
  std::shared_ptr<const AtmModel> model_;
};

#endif // ANGLE_COMP_CALCULATOR
