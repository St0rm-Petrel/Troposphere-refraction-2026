#ifndef REFRACTIONSELECTION_H
#define REFRACTIONSELECTION_H

#include <QWidget>
#include <memory>
#include "angle_diff_calculator.h"
#include "../lib/refraction_model.h"

// Members are destroyed in reverse order. The model borrows its calculator
// and some models also borrow the atmosphere directly.
struct RefractionSetup
{
    std::shared_ptr<AtmModel> atmosphere;
    std::unique_ptr<AngleDifferenceCalculator> calculator;
    std::unique_ptr<RefractionModel> model;
};

namespace Ui
{
    class RefractionSelection;
}

class RefractionSelection : public QWidget
{
    Q_OBJECT

public:
    explicit RefractionSelection(QWidget *parent = nullptr);
    RefractionSetup create_refraction_model(std::shared_ptr<AtmModel> atmosphere);
    int get_refr_index() const;
    ~RefractionSelection();

private:
    Ui::RefractionSelection *ui;
};

#endif // REFRACTIONSELECTION_H
