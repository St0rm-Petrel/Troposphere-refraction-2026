#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <cmath>
#include <memory>
#include <QMessageBox>
#include "refractionselection.h"
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // рассчитать
    connect(ui->count_button, &QPushButton::clicked,
            this, &MainWindow::CalculateButton);

    ui->graph->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
}

void MainWindow::CalculateButton()
{
    // параметры геометрии
    double h_a = ui->dir_geom_input->get_h_a();
    double h_s = ui->dir_geom_input->get_h_s();
    double r = ui->dir_geom_input->get_r();

    auto createSetup = [this](auto *atmSelection, auto *refrSelection) {
        std::shared_ptr<AtmModel> atmosphere(atmSelection->create_atmospheric_model());
        auto setup = refrSelection->create_refraction_model(atmosphere);
        if (!setup.atmosphere)
            QMessageBox::warning(this, "Ошибка", "Выбранная модель атмосферы недоступна.");
        else if (!setup.model)
            QMessageBox::warning(this, "Ошибка",
                "Выбранная модель преломления недоступна или несовместима с атмосферой.");
        return setup;
    };

    auto direct = createSetup(ui->dir_atm_sel, ui->dir_refr_sel);
    if (!direct.model)
        return;

    Calculate calc;
    CalculatedResult res = calc.calculate_direct(
        h_a, h_s, r, direct.model.get(), direct.atmosphere.get());

    auto inverse = createSetup(ui->rev_atm_sel, ui->rev_refr_sel);
    if (!inverse.model)
        return;

    ReverseResult res_rev = inverse.model->reverse(h_a, res.psi_d, r);

    ui->graph->clearGraphs();
    ui->graph->clearItems();
    draw_plot(h_a, h_s, res.psi_d, res.psi_g, res.d, Qt::blue);
    draw_plot(h_a, h_s_rev, res_rev.psi_d, res_rev.psi_g, res_rev.d, Qt::red);
    ui->graph->rescaleAxes();
    ui->graph->xAxis->scaleRange(1.1);
    ui->graph->yAxis->scaleRange(1.1);
    ui->graph->replot();

    cout_results(res, res_rev);
};

void MainWindow::cout_results(const CalculatedResult &res, const CalculatedResult &res_rev)
{
    ui->tableWidget->setItem(0, 1, new QTableWidgetItem(QString::number(res.psi_d * 180.0 / M_PI)));
    ui->tableWidget->setItem(1, 1, new QTableWidgetItem(QString::number(res.psi_g * 180.0 / M_PI)));
    ui->tableWidget->setItem(2, 1, new QTableWidgetItem(QString::number(res.d)));

    ui->tableWidget->setItem(0, 0, new QTableWidgetItem(QString::number(res_rev.psi_d * 180.0 / M_PI)));
    ui->tableWidget->setItem(1, 0, new QTableWidgetItem(QString::number(res_rev.psi_g * 180.0 / M_PI)));
    ui->tableWidget->setItem(2, 0, new QTableWidgetItem(QString::number(res_rev.d)));

    ui->tableWidget->setItem(0, 2, new QTableWidgetItem(QString::number(abs(res.psi_d - res_rev.psi_d) * 180.0 / M_PI)));
    ui->tableWidget->setItem(1, 2, new QTableWidgetItem(QString::number(abs(res.psi_g - res_rev.psi_g) * 180.0 / M_PI)));
    ui->tableWidget->setItem(2, 2, new QTableWidgetItem(QString::number(abs(res.d - res_rev.d))));
}

void MainWindow::draw_ray(QPointF point, double angle, double len, QColor color)
{
    QLineF vector(point, point + QPointF(len, 0));
    vector.setAngle(angle * 180.0 / M_PI);

    auto *line = new QCPItemLine(ui->graph);

    line->start->setCoords(vector.p1().x(), vector.p1().y());
    line->end->setCoords(vector.p2().x(), vector.p2().y());

    line->setPen(QPen(color, 2));
    line->setHead(QCPLineEnding::esSpikeArrow);
}

void MainWindow::draw_point(double x, double y, QColor color)
{
    QCPGraph *point = ui->graph->addGraph();

    point->setLineStyle(QCPGraph::lsNone);
    point->setScatterStyle(
        QCPScatterStyle(QCPScatterStyle::ssDisc, QPen(color), QBrush(color), 8));

    point->addData(x, y);
}

void MainWindow::draw_plot(double h_a,
                           double h_s,
                           double psi_d,
                           double psi_g,
                           double d,
                           QColor color)
{

    double len = d / 2;
    double sign = h_a < h_s? -1.0 : 1.0;
    draw_ray(QPointF(0, h_a), -sign * psi_d, len, color);       // луч РЛС прямая
    draw_ray(QPointF(d, h_s), M_PI - sign * psi_g, len, color); // луч цель прямая
    draw_point(0, h_a, Qt::black);
    draw_point(d, h_s, Qt::black);
}

MainWindow::~MainWindow()
{
    delete ui;
}
