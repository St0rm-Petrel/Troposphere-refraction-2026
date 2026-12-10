#ifndef EXP_ATM_MODEL_H
#define EXP_ATM_MODEL_H

#include "atm_model.h"
#include <cmath>

class ExpAtmModel : public AtmModel {
public:
  virtual ~ExpAtmModel() = default;

  double N_h(double h) const override {
    return N_s_ * std::exp(-(h - h_s_) / H_);
  }

  double H() const noexcept { return H_; }
  double N_s() const noexcept { return N_s_; }

  double N_s_getter() const noexcept { return N_s_; }

  ExpAtmModel(double N_s, double h_s, double H) noexcept
      : N_s_(N_s), h_s_(h_s), H_(H) {}

private:
  double N_s_;
  double h_s_;
  double H_;
};

#endif // EXP_ATM_MODEL_H
