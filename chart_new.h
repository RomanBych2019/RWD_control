#ifndef CHART_NEW_H
#define CHART_NEW_H

#include <QtCharts/QChartGlobal>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtWidgets/QWidget>
#include <QtWidgets/QGraphicsWidget>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGraphicsGridLayout>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGroupBox>
#include <QtCharts/QLineSeries>
#include <QDialog>
#include <QWidget>

#include "qcustomplot.h"

#include <QDebug>

QT_CHARTS_USE_NAMESPACE

struct MBDATA { /// данные по датчикам
    float p1, p2, p3, t1, t2, w;
};

namespace Ui {
class Chart_new;
}

class Chart_new : public QDialog
{
    Q_OBJECT

public:
    explicit Chart_new(QWidget *parent = nullptr);
    void update(const MBDATA &newData, const QDateTime &timestamp);
    void replot();
    void replot_save();
    void rescale();
    void clear();
    QString getName();
    void setName(QString &str);
    void timerStart(QDateTime time_start);
    void timerStop();

    void setTimeStart(QDateTime time);
    void newGrid();
    QString get_chart_image_patch();
    void save_image_report();
    //  void slotAddPodpisProbe(QCPItemTracer *tracer);

    ~Chart_new();

private:

    QMenu* m_menu;
    enum GRAPH{
        Pressure1 = 0,
        Pressure2 = 1,
        Pressure3 = 2,
        Temperature1 = 3,
        Temperature2 = 4,
        Weight = 5,
        COUNT = 6
    } GRAPH;

    QVector <QCPItemText*> label{};
    std::vector <std::vector<QString>>  label_legend{};
    std::vector <QCPItemLine*> lines{};
    std::vector <QCPItemTracer*> trasers_legend{};
    QCPItemText *allLabel;
    double coordXStart{};
    Ui::Chart_new *ui;
    quint32 counterTicks = 0;
    quint64 timeStart = 0;
    const quint32 RANGE_TICKS_TO_DISPLAY = 120;
    float MAX_RANGE_VALUE = 200.0;
    float MIN_RANGE_VALUE = 0.0;
    bool timer_start = false;
    std::vector <QTime> time{};
    std::vector<QCPItemRect*> rect{};
    std::vector<QCPItemRect*> rect_big{};
    QString chart_image_patch;

    /*  двигаем легенду */
    bool draggingLegend;
    QPointF dragLegendOrigin;

    void addPodpis(QCPItemTracer *tr, double coordX, double coordY = 5.0);
    void deleteAllLegend();
    void addRectangleColor(QDateTime time_stop);

private slots:

    void slotTextLegendChanget (const QString & text);
    void slotMousePress(QMouseEvent *event);
    void slotRightMousePress (QMouseEvent *event);
    void slotAddPodpis(QMouseEvent *event);
    void on_checkBoxTemper_1_stateChanged(int arg1);
    void on_checkBoxTemper_2_stateChanged(int arg1);
    void on_checkBoxPress_1_stateChanged(int arg1);
    void on_checkBoxPress_2_stateChanged(int arg1);
    void on_checkBoxPress_3_stateChanged(int arg1);
    void on_pushButton_clicked();
    void on_pushButton_2_clicked();
    void on_lineEdit_name_textChanged(const QString &arg1);
    void on_pushButton_resetDuration_clicked();
    void on_checkBox_averaging_stateChanged(int arg1);
    void on_checkBox_Tenzo_stateChanged(int arg1);
    void on_pushButton_rem_leg_clicked();

    void on_checkBox_legend_stateChanged(int arg1);

    void on_checkBoxcontrolPoints_stateChanged(int arg1);

    /*  двигаем легенду */
    void mouseMoveSignal(QMouseEvent *event);
    void mousePressSignal(QMouseEvent *event);
    void mouseReleaseSignal(QMouseEvent *event);
    void beforeReplot();

signals:
    void isAveraging(int arg);

private:
    QList<QLineSeries *> m_series;
    QMap<QDateTime, QVector<float>> db;

    QCPTextElement *title;

    QChartView *m_chartView;
    QGridLayout *m_mainLayout;
    QGridLayout *m_fontLayout;

    QCustomPlot *customPlot;    // Объявляем графическое полотно
    QCPCurve *verticalLine;     // Объявляем объект для вертикальной линии
    QCPItemTracer *tracer;      // Трасировщик1 по точкам графика
    QCPItemTracer *tracer_2;    // Трасировщик2 (пунктирная линия) по точкам графика

    QVector <QCPGraph*> vec_grapics;

    void Range (double n);

    virtual void keyReleaseEvent(QKeyEvent *event);
    virtual void keyPressEvent(QKeyEvent *event);

};

#endif // CHART_NEW_H
