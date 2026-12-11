#include "refractionselection.h"
#include "ui_refractionselection.h"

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

RefractionModel *RefractionSelection::create_refraction_model()
{
    int index = get_refr_index();
    switch (index)
    {
    case 0:
        return new RefractionModelWithoutCurvature();
    case 1:
        return new RefractionModelK1();
    case 2:
        return new RefractionModelK43();
    default:
        return new RefractionModelWithoutCurvature();
    }
}

RefractionModel *RefractionSelection::create_refraction_model(
    ExpAtmModel &atmosphere)
{
    int index = get_refr_index();
    switch (index)
    {
    case 3:
        return new RefractionModelAnalyticalAverageK(atmosphere);
    case 4:
        return new RefractionModelAnalyticalAverageP(atmosphere);
    default:
        return nullptr;
    }
}
