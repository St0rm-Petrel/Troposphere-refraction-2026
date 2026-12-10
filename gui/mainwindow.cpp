#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <cmath>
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
    int refr_index = ui->dir_refr_sel->get_refr_index();
    int atm_index = ui->dir_atm_sel->get_atm_index();
    int refr_index_rev = ui->rev_refr_sel->get_refr_index();
    int atm_index_rev = ui->rev_atm_sel->get_atm_index();

    // параметры геометрии
    double h_a = ui->dir_geom_input->get_h_a();
    double h_s = ui->dir_geom_input->get_h_s();
    double r = ui->dir_geom_input->get_r();

    Calculate calc;
    AtmModel *atmModel = ui->dir_atm_sel->create_atmospheric_model();

    if (atmModel == nullptr)
    {
        return;
    }

    RefractionModel *refrModel = nullptr;

    if (refr_index == 3 || refr_index == 4)
    {
        ExpAtmModel *expAtm = dynamic_cast<ExpAtmModel *>(atmModel);

        if (expAtm == nullptr)
        {
            QMessageBox::warning(
                this,
                "Ошибка",
                "Для выбранной модели преломления необходима экспоненциальная модель атмосферы.");
            delete atmModel;
            return;
        }

        refrModel = ui->dir_refr_sel->create_refraction_model(*expAtm);
    }

    else
    {
        refrModel = ui->dir_refr_sel->create_refraction_model();
    }

    CalculatedResult res = calc.calculate_direct(h_a, h_s, r, refrModel, atmModel);

    delete refrModel;
    delete atmModel;

    // обратная задача

    CalculatedResult res_rev;
    res_rev.psi_d = res.psi_d;
    res_rev.psi_g = res.psi_g + (3.14 / 180.0);
    res_rev.d = res.d + 10;
    Calculate calc_rev;
    AtmModel *atmModel_rev = ui->rev_atm_sel->create_atmospheric_model();

    if (atmModel_rev == nullptr)
    {
        return;
    }

    RefractionModel *refrModel_rev = nullptr;

    if (refr_index_rev == 3 || refr_index_rev == 4)
    {
        ExpAtmModel *expAtm = dynamic_cast<ExpAtmModel *>(atmModel_rev);

        if (expAtm == nullptr)
        {
            QMessageBox::warning(
                this,
                "Ошибка",
                "Для выбранной модели преломления необходима экспоненциальная модель атмосферы.");
            delete atmModel_rev;
            return;
        }

        refrModel_rev = ui->rev_refr_sel->create_refraction_model(*expAtm);
    }

    else
    {
        refrModel_rev = ui->rev_refr_sel->create_refraction_model();
    }

    //CalculatedResult res = calc_rev.calculate_direct(h_a, h_s, r, refrModel, atmModel);*/

    delete refrModel_rev;
    delete atmModel_rev;

    ui->graph->clearGraphs();
    ui->graph->clearItems();
    draw_plot(h_a, h_s, res.psi_d, res.psi_g, res.d, Qt::blue);
    draw_plot(h_a, h_s, res_rev.psi_d, res_rev.psi_g, res_rev.d, Qt::red);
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
