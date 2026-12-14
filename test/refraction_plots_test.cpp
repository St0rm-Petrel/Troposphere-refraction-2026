// Figures 2.35-2.43. Build in the same Boost.Test target as water_vapour_test.cpp.
#ifdef TEST_PLOTS

#if !defined(WIN32) && !defined(BOOST_TEST_DYN_LINK)
#define BOOST_TEST_DYN_LINK
#endif
#include <boost/test/unit_test.hpp>

#include "angle_analyt_calculator.h"
#include "angle_comp_calculator.h"
#include "exp_atm_model_descend.h"
#include "integration_model.h"
#include "seg_atm_model.h"

#include "qcustomplot.h"
#include <QApplication>
#include <QDir>
#include <array>
#include <cmath>
#include <memory>

namespace {
struct Figure {
    int number;
    int true_N_s;
    int used_N_s;
    int range_km;
};

constexpr Figure figures_orig[] = {
    {35, 250, 250, 100}, {36, 313, 313, 100}, {37, 400, 400, 100},
    {38, 250, 250, 30},  {39, 400, 400, 30},  {40, 250, 313, 100},
    {41, 400, 313, 100}, {42, 250, 313, 30},  {43, 400, 313, 30}
};

constexpr Figure figures[] = {
    {35, 250, 250, 100}, {36, 313, 313, 100}, {37, 400, 400, 100},
    {38, 250, 250, 30},  {39, 400, 400, 30},  {40, 250, 313, 100},
    {41, 400, 313, 100}, {42, 250, 313, 30},  {43, 400, 313, 30}
};

struct Models {
    static constexpr double h_s = 0.0; // surface endpoint, metres
    SegAtmModel segmented;
    std::shared_ptr<AtmModel> shared_segmented;

    ExpAtmModel3k exp_He;              // (2.29)
    ExpAtmModel15k exp_Hb;             // (2.30), constants (2.31)
    AngleComputationalCalculator segmented_angles;
    AngleAnalyticalCalculator exponential_angles;
    RefractionModelIterativeIntegration reference;
    RefractionModelIterativeIntegration approximate;
    RefractionModelK1 geometry;
    RefractionModelK43 four_thirds;
    RefractionModelAnalyticalAverageK mean_k_1;
    RefractionModelAnalyticalAverageK mean_k_2;
    RefractionModelAnalyticalAverageP mean_rho;

    explicit Models(const Figure& f)
        : segmented(f.true_N_s, h_s), exp_He(f.used_N_s, h_s), exp_Hb(f.used_N_s, h_s),
          shared_segmented(std::make_shared<SegAtmModel>(f.true_N_s, h_s)),
          segmented_angles(shared_segmented), exponential_angles(exp_Hb),
          reference(segmented_angles), approximate(exponential_angles),
          mean_k_1(exp_He), mean_k_2(exp_Hb), mean_rho(exp_Hb) {}
};

struct Series {
    RefractionModel& model;
    const char* name;
    Qt::GlobalColor color;
    Qt::PenStyle style;
};

void draw_figure(const Figure& f, const QDir& output) {
    Models models(f);
    const Series series[] = {
        {models.reference, "Numerical integration", Qt::black, Qt::DotLine},
        {models.approximate, "Numerical integration (exponential)", Qt::blue, Qt::SolidLine},
        {models.geometry, "Geometric model", Qt::green, Qt::DashLine},
        {models.four_thirds, "Effective radius 4/3", Qt::green, Qt::SolidLine},
        {models.mean_k_1, "Mean k (method 1)", Qt::magenta, Qt::SolidLine},
        {models.mean_k_2, "Mean k (method 2)", Qt::red, Qt::SolidLine},
        {models.mean_rho, "Mean rho", Qt::cyan, Qt::SolidLine}
    };

    QCustomPlot plot;
    plot.resize(1000, 720);
    plot.plotLayout()->insertRow(0);
    const QString title = QString("Figure 2.%1    R = %2 km    True Ns = %3    Used Ns = %4")
        .arg(f.number).arg(f.range_km).arg(f.true_N_s).arg(f.used_N_s);
    plot.plotLayout()->addElement(0, 0, new QCPTextElement(&plot, title));
    plot.legend->setVisible(true);
    plot.xAxis->setLabel(QString::fromUtf8("Depression-angle error, °"));
    plot.yAxis->setLabel("Altitude, km");

    const bool long_range = f.range_km == 100;
    const double x_limit = long_range ? 0.15 : 0.06;
    const double max_km = long_range ? 30.0 : 15.0;
    plot.xAxis->setRange(-x_limit, x_limit);
    plot.yAxis->setRange(0, max_km);
    QSharedPointer<QCPAxisTickerFixed> y_ticks(new QCPAxisTickerFixed);
    y_ticks->setTickStep(3.0);
    plot.yAxis->setTicker(y_ticks);

    // QCPCurve preserves altitude order even where the error reverses direction.
    std::array<QCPCurve*, sizeof(series) / sizeof(series[0])> curves;
    for (std::size_t j = 0; j < curves.size(); ++j) {
        curves[j] = new QCPCurve(plot.xAxis, plot.yAxis);
        curves[j]->setName(series[j].name);
        curves[j]->setPen(QPen(series[j].color, 2, series[j].style));
    }

    // The booklet shows the axes and curve endpoints but gives no sampling grid.
    const double min_km = long_range ? 1.25 : 0.625;
    constexpr int intervals = 120;
    const double R = 1000.0 * f.range_km;
    const double degrees = 180.0 / std::acos(-1.0);
    for (int i = 0; i <= intervals; ++i) {
        const double km = min_km + (max_km - min_km) * i / intervals;
        const double h_a = 1000.0 * km;
        BOOST_TEST_CONTEXT("Figure 2." << f.number << ", h_a = " << h_a << " m") {
            const double ref = models.reference.calculate(h_a, Models::h_s, R).psi_d;
            BOOST_REQUIRE(std::isfinite(ref));
            for (std::size_t j = 0; j < curves.size(); ++j) {
                BOOST_TEST_CONTEXT(series[j].name) {
                    const double psi_d = j == 0 ? ref :
                        series[j].model.calculate(h_a, Models::h_s, R).psi_d;
                    BOOST_REQUIRE(std::isfinite(psi_d));
                    curves[j]->addData(i, (psi_d - ref) * degrees, km);
                }
            }
        }
    }
    plot.replot();
    const auto file = output.filePath(QString("figure_2_%1.png").arg(f.number));
    BOOST_REQUIRE_MESSAGE(plot.savePng(file), "Could not write " << file.toStdString());
}
} // namespace

BOOST_AUTO_TEST_SUITE(test_refraction_plots)
BOOST_AUTO_TEST_CASE(figures_2_35_to_2_43, *boost::unit_test::label("plot")) {
    int argc = 1;
    char name[] = "refraction_plots";
    char* argv[] = {name, nullptr};
    std::unique_ptr<QApplication> application;
    if (!QCoreApplication::instance())
        application.reset(new QApplication(argc, argv));
    BOOST_REQUIRE(qobject_cast<QApplication*>(QCoreApplication::instance()));

    QDir output(QDir::current().filePath("refraction_plots"));
    BOOST_REQUIRE_MESSAGE(output.mkpath("."), "Could not create " << output.path().toStdString());
    for (const auto& f : figures)
        draw_figure(f, output);
}
BOOST_AUTO_TEST_SUITE_END()
#endif // TEST_PLOTS
