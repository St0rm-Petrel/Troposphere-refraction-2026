#ifndef REFRACTION_MODEL_H
#define REFRACTION_MODEL_H

#include "exp_atm_model.h"

struct CalculatedResult {
    double d;
    double psi_d;
    double psi_g;
};

struct ReverseResult {
    double h_s;
    double d;
    double psi_g;
};


class RefractionModel {
public:
    virtual CalculatedResult calculate(double h_a, double h_s, double R) = 0;
    virtual ReverseResult reverse(double h_a, double psi_d, double R);
    virtual ~RefractionModel() = default;

    static constexpr double R_e = 6378000;
};

class RefractionModelWithoutCurvature : public RefractionModel {
public:
    CalculatedResult calculate(double h_a, double h_s, double R) override;
};

class RefractionModelWithCurvature : public RefractionModel {
public:
    RefractionModelWithCurvature() = default;   // конструктор без k
    virtual double K(double h_a, double h_s, double R) = 0;
    CalculatedResult calculate(double h_a, double h_s, double R) override;
};

class RefractionModelK43 : public RefractionModelWithCurvature {
public:
    RefractionModelK43() {};
    double K(double h_a, double h_s, double R) override;
};

class RefractionModelK1 : public RefractionModelWithCurvature {
public:
    RefractionModelK1() {};
    double K(double h_a, double h_s, double R) override;
};

class RefractionModelAnalyticalAverageK: public RefractionModelWithCurvature {
public:
    RefractionModelAnalyticalAverageK(ExpAtmModel& atmosphere) : atmosphere(atmosphere) {};
    double K(double h_a, double h_s, double R) override;
private:
    ExpAtmModel& atmosphere;
};

class RefractionModelAnalyticalAverageP: public RefractionModelWithCurvature {
public:
    RefractionModelAnalyticalAverageP(ExpAtmModel& atmosphere) : atmosphere(atmosphere) {};
    double K(double h_a, double h_s, double R) override;
private:
    ExpAtmModel& atmosphere;
};

class RefractionModelComputationalAverageK: public RefractionModelWithCurvature {
public:
    RefractionModelComputationalAverageK(AtmModel& atmosphere) : atmosphere(atmosphere) {};
    double K(double h_a, double h_s, double R) override;
private:
    AtmModel& atmosphere;
};

class RefractionModelComputationalAverageP: public RefractionModelWithCurvature {
public:
    RefractionModelComputationalAverageP(AtmModel& atmosphere) : atmosphere(atmosphere) {};
    double K(double h_a, double h_s, double R) override;
private:
    AtmModel& atmosphere;
};


#endif  // REFRACTION_MODEL_H
