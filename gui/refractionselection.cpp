#include "refractionselection.h"
#include "ui_refractionselection.h"

#include "angle_analyt_calculator.h"
#include "angle_comp_calculator.h"
#include "integration_model.h"

RefractionSelection::RefractionSelection(QWidget *parent)
    : QWidget(parent), ui(new Ui::RefractionSelection)
{
    ui->setupUi(this);
}

RefractionSelection::~RefractionSelection()
{
    delete ui;
}

int RefractionSelection::get_refr_index() const
{
    return ui->rev_ref_combo->currentIndex(); 
}

RefractionSetup RefractionSelection::create_refraction_model(
    std::shared_ptr<AtmModel> atmosphere)
{
    RefractionSetup setup;
    setup.atmosphere = atmosphere;
    if (!atmosphere)
        return setup;

    const int index = get_refr_index();
    switch (index)
    {
    case 0:
        setup.model = std::make_unique<RefractionModelWithoutCurvature>();
        break;
    case 1:
        setup.model = std::make_unique<RefractionModelK1>();
        break;
    case 2:
        setup.model = std::make_unique<RefractionModelK43>();
        break;
    case 4:
        setup.model = std::make_unique<RefractionModelComputationalAverageK>(*atmosphere);
        break;
    case 6:
        setup.model = std::make_unique<RefractionModelComputationalAverageP>(*atmosphere);
        break;
    case 8:
        setup.calculator = std::make_unique<AngleComputationalCalculator>(atmosphere);
        setup.model = std::make_unique<RefractionModelIterativeIntegration>(*setup.calculator);
        break;
    case 3:
    case 5:
    case 7:
    {
        auto *expAtm = dynamic_cast<ExpAtmModel *>(atmosphere.get());
        if (!expAtm)
            return setup;

        if (index == 3)
            setup.model = std::make_unique<RefractionModelAnalyticalAverageK>(*expAtm);
        else if (index == 5)
            setup.model = std::make_unique<RefractionModelAnalyticalAverageP>(*expAtm);
        else
        {
            setup.calculator = std::make_unique<AngleAnalyticalCalculator>(*expAtm);
            setup.model = std::make_unique<RefractionModelIterativeIntegration>(*setup.calculator);
        }
        break;
    }
    }
    return setup;
}
