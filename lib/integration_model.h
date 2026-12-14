#ifndef INTEGRATION_MODEL_H
#define INTEGRATION_MODEL_H

#include "refraction_model.h"
#include "angle_diff_calculator.h"

class RefractionModelTracer: public RefractionModel {
public:
    RefractionModelTracer(AngleDifferenceCalculator& angle_calculator) : angle_calculator(angle_calculator) {};
protected:
    AngleDifferenceCalculator& angle_calculator;
};

class RefractionModelIterativeIntegration: public RefractionModelTracer {
public:
    RefractionModelIterativeIntegration(AngleDifferenceCalculator& angle_calculator) : RefractionModelTracer(angle_calculator) {};
    CalculatedResult calculate(double h_a, double h_s, double R) override;
};


#endif  // INTEGRATION_MODEL_H
