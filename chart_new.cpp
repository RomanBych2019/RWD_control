#include "chart_new.h"
#include "ui_chart_new.h"
#include <algorithm>

#include <QtCharts>
#include <QDateTime>
#include <QDebug>
#include <QPen>
#include <QThread>



class QCustomPlotUpdater : public QObject {
public:
    QCustomPlotUpdater(QPointer<QCustomPlot> const& plot)
        : plot_(plot),
          thread_(new QThread) {
        connect(thread_, &QThread::finished, this, &QObject::deleteLater);
        connect(thread_, &QThread::started, &updater_, qOverload<>(&QTimer::start));
        connect(&updater_, &QTimer::timeout, this, &QCustomPlotUpdater::replot);
        updater_.setInterval(std::chrono::milliseconds(500));
    }
    void start() {
        thread_->start();
    }

private:
    void replot() {
        plot_->replot(QCustomPlot::rpRefreshHint);
    }

    QPointer<QCustomPlot> plot_;
    QPointer<QThread> thread_;
    QTimer updater_;
};

Chart_new::Chart_new(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Chart_new)
{
    ui->setupUi(this);
    customPlot = new QCustomPlot(); // Инициализируем графическое полотно

    auto* const updater = new QCustomPlotUpdater(customPlot);
    updater->start();

    ui->horizontalLayout->addWidget(customPlot);  // Устанавливаем customPlot в окно приложения

    customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
    customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
    customPlot->axisRect()->setRangeDrag(Qt::Horizontal) ;   // Включаем перетаскивание только по горизонтальной оси
    customPlot->axisRect()->setRangeZoom(Qt::Horizontal);   // Включаем удаление/приближение только по горизонтальной оси
    customPlot->rescaleAxes(false);

    // configure bottom axis to show date instead of number:
    QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    dateTicker->setDateTimeFormat("mm:ss.z");
    customPlot->xAxis->setTicker(dateTicker);
    timeStart = QDateTime::currentDateTime().toMSecsSinceEpoch();

    // Добавление графиков датчиков
    for (int i = 0; i < GRAPH::COUNT; i++) {
        QCPGraph *graphic;          // Объявляем график
        if (i == GRAPH::Temperature1 || i == GRAPH::Temperature2)
            graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis2);
        else
            graphic = new QCPGraph(customPlot->xAxis, customPlot->yAxis);

        graphic->setLineStyle(QCPGraph::lsLine);
        graphic->setVisible(true);
        vec_grapics.push_back(graphic);
    }

    QPen Pen;
    Pen.setColor(QColor(Qt::blue)); // Устанавливаем цвет графика
    Pen.setWidthF(2);                //ширина линии
    vec_grapics.at(GRAPH::Pressure1)->setPen(Pen);
    vec_grapics.at(GRAPH::Pressure1)->setName("Давление 1");       // Устанавливаем название
    Pen.setColor(QColor(Qt::darkYellow));
    vec_grapics.at(GRAPH::Pressure2)->setPen(Pen);
    vec_grapics.at(GRAPH::Pressure2)->setName("Давление 2");       // Устанавливаем название
    Pen.setColor(QColor(Qt::green));
    vec_grapics.at(GRAPH::Pressure3)->setPen(Pen);
    vec_grapics.at(GRAPH::Pressure3)->setName("Давление газ");       // Устанавливаем название
    Pen.setColor(QColor(Qt::darkMagenta));
    vec_grapics.at(GRAPH::Temperature1)->setPen(Pen);
    vec_grapics.at(GRAPH::Temperature1)->setName("Температура 1");       // Устанавливаем название
    Pen.setColor(QColor(Qt::red));
    vec_grapics.at(GRAPH::Temperature2)->setPen(Pen);
    vec_grapics.at(GRAPH::Temperature2)->setName("Температура 2");       // Устанавливаем название
    Pen.setColor(QColor(Qt::black));
    vec_grapics.at(GRAPH::Weight)->setPen(Pen);
    vec_grapics.at(GRAPH::Weight)->setName("Нагрузка");       // Устанавливаем название
    // Подключаем сигнал от Оси X об изменении видимого диапазона координат к СЛОТу для переустановки формата времени оси.
    //    connect(customPlot->xAxis, SIGNAL(rangeChanged(QCPRange)), this, SLOT(slotRangeChanged(QCPRange)));

    // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
    connect(customPlot, &QCustomPlot::mouseDoubleClick, this, &Chart_new::slotMousePress);

    // Подключаем сигналы событий мыши от полотна графика к слотам для их обработки
    connect(customPlot, &QCustomPlot::mousePress, this, &Chart_new::slotRightMousePress);

    // Инициализируем трассировщики
    tracer = new QCPItemTracer(customPlot);
    tracer_2 = new QCPItemTracer(customPlot);
    tracer->setVisible(false);
    tracer_2->setVisible(false);

    title = new QCPTextElement(customPlot);
    title->setText("");
    title->setFont(QFont("sans", 12, QFont::Bold));
    // then we add it to the main plot layout:
    customPlot->plotLayout()->insertRow(0); // insert an empty row above the axis rect
    customPlot->plotLayout()->addElement(0, 0, title); // place the title in the empty cell we've just created

    QRegExp rx("^[A-Za-zА-Яа-я0-9.№_#()]{48}$");
    QValidator *validator = new QRegExpValidator(rx, this);
    ui->lineEdit_name->setValidator(validator);

    //Включаем Легенду графика
    customPlot->legend->setVisible(true);

    draggingLegend = false;

    connect(customPlot, SIGNAL(mouseMove(QMouseEvent*)), this, SLOT(mouseMoveSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(mousePress(QMouseEvent*)), this, SLOT(mousePressSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(mouseRelease(QMouseEvent*)), this, SLOT(mouseReleaseSignal(QMouseEvent*)));
    connect(customPlot, SIGNAL(beforeReplot()), this, SLOT(beforeReplot()));


    // Устанавливаем Легенду в левый верхний угол графика
//    customPlot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignLeft|Qt::AlignTop);
    customPlot->axisRect()->insetLayout()->setInsetPlacement(0, QCPLayoutInset::ipFree);

    QRectF rect = customPlot->axisRect()->insetLayout()->insetRect(0);
    // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
    QPointF mousePoint((double)customPlot->axisRect()->width(),
                       (double)customPlot->axisRect()->height());
    rect.moveTopLeft(mousePoint-dragLegendOrigin);
    customPlot->axisRect()->insetLayout()->setInsetRect(0, rect);

    newGrid();

    // первоначальное включение графиков

    if (ui->checkBoxPress_1->checkState())
        vec_grapics.at(GRAPH::Pressure1)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Pressure1)->removeFromLegend();
        vec_grapics.at(GRAPH::Pressure1)->setVisible(false);
    }

    if (ui->checkBoxPress_2->checkState())
        vec_grapics.at(GRAPH::Pressure2)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Pressure2)->removeFromLegend();
        vec_grapics.at(GRAPH::Pressure2)->setVisible(false);
    }

    if (ui->checkBoxPress_3->checkState())
        vec_grapics.at(GRAPH::Pressure3)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Pressure3)->removeFromLegend();
        vec_grapics.at(GRAPH::Pressure3)->setVisible(false);
    }

    if (ui->checkBoxTemper_1->checkState())
        vec_grapics.at(GRAPH::Temperature1)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Temperature1)->removeFromLegend();
        vec_grapics.at(GRAPH::Temperature1)->setVisible(false);
    }

    if (ui->checkBoxTemper_2->checkState())
        vec_grapics.at(GRAPH::Temperature2)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Temperature2)->removeFromLegend();
        vec_grapics.at(GRAPH::Temperature2)->setVisible(false);
    }

    if (ui->checkBox_Tenzo->checkState())
        vec_grapics.at(GRAPH::Weight)->setVisible(true);
    else
    {
        vec_grapics.at(GRAPH::Weight)->removeFromLegend();
        vec_grapics.at(GRAPH::Weight)->setVisible(false);
    }
    customPlot->rescaleAxes(false);
    allLabel = new QCPItemText(customPlot);
    allLabel->setText("");
}


Chart_new::~Chart_new()
{
}

//  нажатие правой кнопкой мыши
void Chart_new::slotRightMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::MouseButton::RightButton)
    {
        m_menu = new QMenu;
        QAction* exitAction = m_menu->addAction( "Добавить контрольную точку" );
        connect(exitAction, &QAction::triggered, this, [this, event] () { slotAddPodpis(event); });

        if (m_menu) {
            m_menu->exec(event->globalPos());
        }
    }
}

void Chart_new::slotAddPodpis(QMouseEvent *event) {

    ui->checkBoxcontrolPoints->setChecked(true);

    QCPItemTracer *tr = new QCPItemTracer(customPlot);      // Трасировщик по точкам графика
    tr->setVisible(false);
    // Определяем координату X на графике, где был произведён клик мышью
    double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());
    // По координате X клика мыши определим ближайшие координаты для трассировщика
    double coordY = customPlot->yAxis->pixelToCoord(event->pos().y());
    // По координате X клика мыши определим ближайшие координаты для трассировщика
    tr->setGraphKey(coordX);
    addPodpis(tr, coordX, coordY);
}


//  выделение фоном времени работы таймера
void Chart_new::addRectangleColor(QDateTime time_stop)
{
    if (timer_start) {
        double coordXStop = (time_stop.toMSecsSinceEpoch() - timeStart) / 1000.0;
        //    if (coordXStop - coordXStart < 0.01)
        //        return;
        if (rect.size())
        {
            delete rect.back();
            rect.pop_back();
        }

        QCPItemRect *xRect = new QCPItemRect(customPlot);
        xRect->setVisible(true);
        xRect->setPen(QPen(Qt::transparent));
        xRect->setBrush(QBrush(QColor(100,120,100,25)));
        xRect->topLeft->setType(QCPItemPosition::ptPlotCoords);
        xRect->topLeft->setCoords(coordXStart, 15000 );
        xRect->bottomRight->setType(QCPItemPosition::ptPlotCoords);
        xRect->bottomRight->setCoords(coordXStop, -15000);
        //        coordXStart = coordXStop;
        rect.push_back(xRect);
    }
}


void Chart_new::addPodpis(QCPItemTracer *tr, double coordX, double coordY)
{
    QCPItemLine *l = new QCPItemLine(customPlot);
    QPen Pen;
    Pen.setColor(QColor(Qt::gray)); // Устанавливаем цвет линии
    if (coordY != 5.0) {
        Pen.setWidthF(2);
        Pen.setStyle(Qt::DotLine);
    }
    else {
        Pen.setWidthF(1);
        Pen.setStyle(Qt::SolidLine);
    }
    l->setPen(Pen);
    lines.push_back(l);
    l->start->setCoords(coordX, 15000);
    l->end->setCoords(coordX, -15000);

    QCPItemText *textLabel = new QCPItemText(customPlot);
    label.push_back(textLabel);
    textLabel->setBrush(QBrush(Qt::white));
    textLabel->setText(" " + QString::number(label.size()) + " ");
    textLabel->setFont(QFont("sans", 9, QFont::Bold));
    textLabel->setPen(QPen(Qt::gray)); // show gray border around text
    textLabel->position->setCoords(coordX, coordY); // place position at center/top of axis rect
    allLabel->setBrush(QBrush(Qt::white));
    allLabel->setPositionAlignment(Qt::AlignLeft | Qt::AlignTop);
    allLabel->setTextAlignment (Qt::AlignLeft);
    allLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    allLabel->position->setCoords(0.01, 0.3);

    QString text{};
    std::vector<QString> str{};
    str.push_back(QString::number(label.size()) + ". ");
    label_legend.push_back(str);

    tr->setVisible(false);
    for (int i = 0; i < GRAPH::COUNT;  i++) {
        if (customPlot->graph(i)->visible())
        {
            tr->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
            tr->updatePosition();
            if (QString::number(tracer->position->value()) != "nan")
            {
                if (i == GRAPH::Pressure1)
                    text += "Давление 1: " + QString::number(tr->position->value(), 'f', 0) + " бар  ";
                else if (i == GRAPH::Pressure2)
                    text += "Давление 2: " + QString::number(tr->position->value(), 'f', 0) + " бар  ";
                else if (i == GRAPH::Pressure3)
                    text += "Давление газ: " + QString::number(tr->position->value(), 'f', 0) + " бар  ";
                else if (i == GRAPH::Temperature1)
                    text += "Температура 1: " + QString::number(tr->position->value(), 'f', 0) + " ˚C  ";
                else if (i == GRAPH::Temperature2)
                    text += "Температура 2: " + QString::number(tr->position->value(), 'f', 0) + " ˚C  ";
                else if (i == GRAPH::Weight)
                    text += "Нагрузка: " + QString::number(tr->position->value(), 'f', 0) + " кг";
            }
        }
    }
    label_legend.back().push_back(text);
    allLabel->setFont(QFont("sans", 8));
    text.clear();
    for (const auto &str : label_legend){
        for (auto s : str) {
            text +=s;
        }
        text += "\n";
    }
    text.chop(1);
    allLabel->setText(text);
    allLabel->setBrush(QBrush(Qt::white));
    QLineEdit *line = new QLineEdit(QString::number(label.size()) + ". ");
    ui->verticalLayout_legend->addWidget(line);
    connect(line, SIGNAL(textEdited(QString)), this, SLOT(slotTextLegendChanget(QString)));
}


void Chart_new::slotTextLegendChanget (const QString &text)
{
    for (int i = 0; i < ui->verticalLayout_legend->count(); i++)
    {
        QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(i)->widget());
        if (text == line->text())
        {
            label_legend.at(i).at(0) = text + ": ";
        }
    }

    QString t{};
    for (const auto &str : label_legend){
        for (auto s : str) {
            t +=s;
        }
        t += "\n";
    }
    t.chop(1);
    allLabel->setText(t);
}


void Chart_new::update (const MBDATA &newData, const QDateTime &timestamp)
{
    auto t = (timestamp.toMSecsSinceEpoch() - timeStart) / 1000.0;

    // Объявляем вектора графиков
    vec_grapics.at(GRAPH::Pressure1)->addData(t, newData.p1);
    vec_grapics.at(GRAPH::Pressure2)->addData(t, newData.p2);
    vec_grapics.at(GRAPH::Pressure3)->addData(t, newData.p3);
    vec_grapics.at(GRAPH::Temperature1)->addData(t, newData.t1);
    vec_grapics.at(GRAPH::Temperature2)->addData(t, newData.t2);
    vec_grapics.at(GRAPH::Weight)->addData(t, newData.w);

    float tmp_up = MAX_RANGE_VALUE;
    tmp_up = std::max(tmp_up, newData.p1);
    tmp_up = std::max(tmp_up, newData.p2);
    tmp_up = std::max(tmp_up, newData.p3);
    tmp_up = std::max(tmp_up, newData.t1);
    tmp_up = std::max(tmp_up, newData.t2);
    tmp_up = std::max(tmp_up, newData.w);

    float tmp_down = MIN_RANGE_VALUE;
    tmp_down = std::min(tmp_down, newData.p1);
    tmp_down = std::min(tmp_down, newData.p2);
    tmp_down = std::min(tmp_down, newData.p3);
    tmp_down = std::min(tmp_down, newData.t1);
    tmp_down = std::min(tmp_down, newData.t2);
    tmp_down = std::min(tmp_down, newData.w);

    if (ui->checkBox_autoScale->isChecked()){

        if (t > customPlot->xAxis->range().upper)
        {
            customPlot->xAxis->setRange(0, t + RANGE_TICKS_TO_DISPLAY);
        }

        if (tmp_up > MAX_RANGE_VALUE) {
            MAX_RANGE_VALUE = tmp_up + 10.0;
        }
        if (tmp_down < MIN_RANGE_VALUE) {
            MIN_RANGE_VALUE = tmp_down - 10.0;
        }
        customPlot->yAxis->setRange(MIN_RANGE_VALUE, MAX_RANGE_VALUE);
    }

    addRectangleColor(timestamp);
}


void Chart_new::replot()
{
    if (vec_grapics.size() > 1){
        customPlot->replot(QCustomPlot::rpRefreshHint);
    }
}

// Отрисовка сохраненных графиков
void Chart_new::replot_save()
{
    for (auto i = 0; i < vec_grapics.size(); i++)
    {
        vec_grapics.at(i)->setVisible(true);
    }
    ui->checkBoxPress_1->setCheckState(Qt::Checked);
    ui->checkBoxPress_2->setCheckState(Qt::Checked);
    ui->checkBoxPress_3->setCheckState(Qt::Checked);
    ui->checkBoxTemper_1->setCheckState(Qt::Checked);
    ui->checkBoxTemper_2->setCheckState(Qt::Checked);
    ui->checkBox_Tenzo->setCheckState(Qt::Checked);

    //    this->replot();
}

void Chart_new::rescale()
{
    if (vec_grapics.size() > 1) {
        if (ui->checkBox_autoScale->isChecked()){
            customPlot->rescaleAxes(true);      // Масштабируем график по данным
            //            this->replot();
        }
        else
            customPlot->rescaleAxes(false);
    }
}

void Chart_new::clear()
{
    for (auto i = 0; i < vec_grapics.size(); i++)
        customPlot->graph(i)->data().data()->clear();

    MAX_RANGE_VALUE = 200.0;
    MIN_RANGE_VALUE = 0.0;

    on_pushButton_resetDuration_clicked();

    timeStart = QDateTime::currentDateTime().toMSecsSinceEpoch();
    customPlot->xAxis->setRange(0, RANGE_TICKS_TO_DISPLAY);

    deleteAllLegend();

    for (auto &r : rect)
        delete r;
    rect.clear();

    for (auto &r : rect_big)
        delete r;
    rect_big.clear();
}

QString Chart_new::getName()
{
    return ui->lineEdit_name->text();
}

void Chart_new::setName(QString &str)
{
    ui->lineEdit_name->setText(str);
    title->setText(str);
}

void Chart_new::timerStart(QDateTime time_start)
{
    QCPItemTracer *tracer_start_timer = new QCPItemTracer(customPlot);
    tracer_start_timer->setGraphKey((time_start.toMSecsSinceEpoch() - timeStart) / 1000.0);
    tracer_start_timer->setGraph(customPlot->graph(GRAPH::Pressure1));
    coordXStart = tracer_start_timer->position->key();
    timer_start = true;
    addPodpis(tracer_start_timer, coordXStart);
}

void Chart_new::timerStop()
{
    timer_start = false;
    if (rect.size())
    {
        QCPItemRect *xRect = new QCPItemRect(customPlot);
        xRect->setVisible(true);
        xRect->setPen(QPen(Qt::transparent));
        xRect->setBrush(QBrush(QColor(100,120,100,25)));
        xRect->topLeft->setType(QCPItemPosition::ptPlotCoords);
        xRect->topLeft->setCoords(rect.back()->topLeft->coords());
        xRect->bottomRight->setType(QCPItemPosition::ptPlotCoords);
        xRect->bottomRight->setCoords(rect.back()->bottomRight->coords());

        delete rect.back();
        rect.pop_back();

        rect_big.push_back(xRect);
    }
}


void Chart_new::setTimeStart(QDateTime time)
{
    timeStart = time.toMSecsSinceEpoch();
}

//void Chart_new::slotRangeChanged(const QCPRange &newRange)
//{

//}

void Chart_new::slotMousePress(QMouseEvent *event)
{
    tracer->setVisible(true);
    tracer_2->setVisible(true);
    // Определяем координату X на графике, где был произведён клик мышью
    double coordX = customPlot->xAxis->pixelToCoord(event->pos().x());

    // По координате X клика мыши определим ближайшие координаты для трассировщика
    tracer->setGraphKey(coordX);

    // Выводим координаты точки графика, где установился трассировщик, в lineEdit
    QDateTime timestamp;
    timestamp.setTime_t(tracer->position->key());

    for (int i = 0; i < GRAPH::COUNT;  i++) {
        if (customPlot->graph(i)->visible())
        {
            tracer->setGraph(customPlot->graph(i));   // Трассировщик будет работать с графиком i
            tracer->updatePosition();
            if (QString::number(tracer->position->value()) != "nan")
            {
                if (i == GRAPH::Pressure1)
                    customPlot->graph(i)->setName("Давление 1: " + QString::number(tracer->position->value(), 'f', 0) + " бар");
                else if (i == GRAPH::Pressure2)
                    customPlot->graph(i)->setName("Давление 2: " + QString::number(tracer->position->value(), 'f', 0) + " бар");
                else if (i == GRAPH::Pressure3)
                    customPlot->graph(i)->setName("Давление газ: " + QString::number(tracer->position->value(), 'f', 0) + " бар");
                else if (i == GRAPH::Temperature1)
                    customPlot->graph(i)->setName("Температура 1: " + QString::number(tracer->position->value(), 'f', 1) + " ˚C");
                else if (i == GRAPH::Temperature2)
                    customPlot->graph(i)->setName("Температура 2: " + QString::number(tracer->position->value(), 'f', 1) + " ˚C");
                if (i == GRAPH::Weight)
                    customPlot->graph(i)->setName("Нагрузка: " + QString::number(tracer->position->value(), 'f', 0) + " кг");
            }
        }
        else
        {
            if (i == GRAPH::Pressure1)
                customPlot->graph(i)->setName("Давление 1:");
            else if (i == GRAPH::Pressure2)
                customPlot->graph(i)->setName("Давление 2:");
            else if (i == GRAPH::Pressure3)
                customPlot->graph(i)->setName("Давление газ:");
            else if (i == GRAPH::Temperature1)
                customPlot->graph(i)->setName("Температура 1:");
            else if (i == GRAPH::Temperature2)
                customPlot->graph(i)->setName("Температура 2:");
            if (i == GRAPH::Weight)
                customPlot->graph(i)->setName("Нагрузка:");
        }
    }

    auto _t = tracer->position->key();

    QTime t(0,0,0,0);
    t = t.addMSecs(1000 * double(_t));

    /*--- расчет разницы по времени между 2-мя кликами ---*/

    if (time.size() < 2)
        time.push_back(t);
    else
        time.at(1) = t;

    if (time.size() == 1)
    {
        ui->label_time1->setText("t1: " + time.at(0).toString("mm:ss.zzz"));
        tracer_2->setGraphKey(coordX);
        tracer_2->setPen(Qt::DashLine);
        tracer_2->updatePosition();
    }
    if (time.size() == 2)
    {
        ui->label_time2->setText("t2: " + time.at(1).toString("mm:ss.zzz"));
        qint64 y, z;
        y = QTime::currentTime().secsTo(time.at(0));
        z = QTime::currentTime().secsTo(time.at(1));
        QTime t(0,0,0,0);
        t = t.addMSecs(1000 * double(std::abs(z-y)));
        ui->label_durtion_2_1->setText("Δt: " + t.toString("mm:ss"));
    }
}

void Chart_new::on_checkBoxTemper_1_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Temperature1)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Temperature1)->addToLegend():  vec_grapics.at(GRAPH::Temperature1)->removeFromLegend();
}

void Chart_new::on_checkBoxTemper_2_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Temperature2)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Temperature2)->addToLegend():  vec_grapics.at(GRAPH::Temperature2)->removeFromLegend();
}

void Chart_new::on_checkBoxPress_1_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Pressure1)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Pressure1)->addToLegend():  vec_grapics.at(GRAPH::Pressure1)->removeFromLegend();
}

void Chart_new::on_checkBoxPress_2_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Pressure2)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Pressure2)->addToLegend():  vec_grapics.at(GRAPH::Pressure2)->removeFromLegend();
}

void Chart_new::on_checkBoxPress_3_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Pressure3)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Pressure3)->addToLegend():  vec_grapics.at(GRAPH::Pressure3)->removeFromLegend();
}

void Chart_new::on_checkBox_Tenzo_stateChanged(int arg1)
{
    vec_grapics.at(GRAPH::Weight)->setVisible(arg1);
    arg1 ?  vec_grapics.at(GRAPH::Weight)->addToLegend():  vec_grapics.at(GRAPH::Weight)->removeFromLegend();
}

void Chart_new::on_pushButton_clicked()
{
    customPlot->rescaleAxes(true);
}

void Chart_new::on_pushButton_2_clicked()
{
    QDateTime timestamp = QDateTime::currentDateTime();
    chart_image_patch = "log/BMP/";
    chart_image_patch += timestamp.toString("dd.MM.yyyy_hh.mm");
    chart_image_patch += "_test_" + getName() + ".bmp";
    customPlot->saveBmp(chart_image_patch, 1000, 480);
}

void Chart_new::on_lineEdit_name_textChanged(const QString &arg1)
{
    title->setText(arg1);
}

void Chart_new::on_pushButton_resetDuration_clicked()
{
    time.clear();
    tracer->setVisible(false);
    tracer_2->setVisible(false);
    ui->label_time1->setText("");
    ui->label_time2->setText("");
    ui->label_durtion_2_1->setText("");

    vec_grapics[GRAPH::Pressure1]->setName("Давление 1");
    vec_grapics[GRAPH::Pressure2]->setName("Давление 2");
    vec_grapics[GRAPH::Pressure3]->setName("Давление газ");

    vec_grapics[GRAPH::Temperature1]->setName("Tемпература 1");
    vec_grapics[GRAPH::Temperature2]->setName("Tемпература 2");

    vec_grapics[GRAPH::Weight]->setName("Нагрузка");
}

void Chart_new::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control){
        customPlot->axisRect()->setRangeZoom(Qt::Vertical);
        customPlot->axisRect()->setRangeDrag(Qt::Vertical) ;   // Включаем перетаскивание по Y

        ui->pushButton_rem_leg->setText("Очистить");
    }
}

void Chart_new::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control)
    {
        customPlot->axisRect()->setRangeZoom(Qt::Horizontal);
        customPlot->axisRect()->setRangeDrag(Qt::Horizontal) ;   // Включаем перетаскивание по X
        ui->pushButton_rem_leg->setText("Удалить");
    }
}

void Chart_new::newGrid()
{
    QCPAxisRect *r = new QCPAxisRect(customPlot);
//    r->setupFullAxesBox(true);
//    r->axis(QCPAxis::atRight, 0)->setTickLabels(true);

//    r->addAxis(QCPAxis::atLeft)->setTickLabelColor(QColor(0, 255, 0));
//    r->addAxis(QCPAxis::atLeft)->setTickLabelColor(QColor(255, 0, 0));

//    customPlot->plotLayout()->addElement(1,1,r);


    customPlot->xAxis->setRange(0, RANGE_TICKS_TO_DISPLAY);

    // Настраиваем шрифт по осям координат
    customPlot->xAxis->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->yAxis->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->yAxis2->setTickLabelFont(QFont(QFont().family(), 8));
    customPlot->xAxis->setLabel("мин:сек.мс");

    /* X Axis: Style */
    customPlot->xAxis->grid()->setPen(QPen(QColor(170, 170, 170, 255), 1, Qt::SolidLine));
    customPlot->xAxis->grid()->setSubGridPen(QPen(QColor(170, 170, 170, 255), 1, Qt::DotLine));
    customPlot->xAxis->grid()->setVisible(true);
    customPlot->xAxis->grid()->setSubGridVisible(true);
    customPlot->xAxis->setBasePen(QPen(QColor(170, 170, 170, 255)));
    customPlot->xAxis->setTickPen(QPen(QColor(170, 170, 170, 255)));
    customPlot->xAxis->setSubTickPen(QPen(QColor(170, 170, 170, 255)));
//    customPlot->xAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    customPlot->xAxis->setTickLabelColor(QColor(50, 50, 50, 255));

    customPlot->yAxis->setRange(MIN_RANGE_VALUE, MAX_RANGE_VALUE);

    /* Y Axis */
    customPlot->yAxis->grid()->setPen(QPen(QColor(170, 170, 170, 255), 1, Qt::SolidLine));
    customPlot->yAxis->grid()->setSubGridPen(QPen(QColor(170, 170, 170, 255), 1, Qt::DotLine));
    customPlot->yAxis->grid()->setVisible(true);
    customPlot->yAxis->grid()->setSubGridVisible(true);
    customPlot->yAxis->setBasePen(QPen(QColor(170, 170, 170, 255)));
    customPlot->yAxis->setTickPen(QPen(QColor(170, 170, 170, 255)));
    customPlot->yAxis->setSubTickPen(QPen(QColor(170, 170, 170, 255)));
//    customPlot->yAxis->setUpperEnding(QCPLineEnding::esSpikeArrow);
    customPlot->yAxis->setTickLabelColor(QColor(50, 50, 50, 255));
    customPlot->yAxis->setLabel("Давление, бар");

    customPlot->yAxis2->setVisible(true);
    customPlot->yAxis2->setTickLabelColor(QColor(255, 50, 50, 255));
    customPlot->yAxis2->setRange(-5.0, 125.0);
    customPlot->yAxis2->setLabel("Температура, °C");
}

QString Chart_new::get_chart_image_patch()
{
    return chart_image_patch;
}

void Chart_new::save_image_report()
{
    on_pushButton_resetDuration_clicked();
    this->replot();

    QDateTime timestamp = QDateTime::currentDateTime();
    chart_image_patch = QApplication::applicationDirPath() + "/log/BMP/";
    chart_image_patch += timestamp.toString("dd.MM.yyyy_hh.mm");
    chart_image_patch += "_report_" + getName() + ".bmp";
    customPlot->saveBmp(chart_image_patch, 1000, 480);
}

void Chart_new::on_checkBox_averaging_stateChanged(int arg1)
{
    emit isAveraging(arg1);
}


void Chart_new::on_pushButton_rem_leg_clicked()
{
    if (ui->pushButton_rem_leg->text() == "Удалить")
    {
        if (ui->verticalLayout_legend->count() > 0)
        {
            QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(ui->verticalLayout_legend->count()-1)->widget());
            delete line;

            delete label.back();
            label.pop_back();

            delete lines.back();
            lines.pop_back();

            label_legend.pop_back();
            QString t{};
            for (const auto &str : label_legend){
                for (auto s : str) {
                    t +=s;
                }
                t += "\n";
            }
            allLabel->setText(t);
        }
    }
    else {
        deleteAllLegend();
    }
}
void Chart_new::deleteAllLegend()
{
    while (ui->verticalLayout_legend->count())
    {
        QLineEdit *line = qobject_cast<QLineEdit*>(ui->verticalLayout_legend->itemAt(0)->widget());
        delete line;
    }

    while (label.size())
    {
        delete label.back();
        label.pop_back();
    }
    while (lines.size())
    {
        delete lines.back();
        lines.pop_back();
    }

    label_legend.clear();
    allLabel->setText("");
}


void Chart_new::on_checkBox_legend_stateChanged(int arg1)
{
    customPlot->legend->setVisible(arg1);
}


void Chart_new::on_checkBoxcontrolPoints_stateChanged(int arg1)
{
    allLabel->setVisible(arg1);
}

/*  двигаем легенду */

void Chart_new::mouseMoveSignal(QMouseEvent *event)
{
    if (draggingLegend)
    {
        QRectF rect = customPlot->axisRect()->insetLayout()->insetRect(0);
        // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
        QPointF mousePoint((event->pos().x()-customPlot->axisRect()->left())/(double)customPlot->axisRect()->width(),
                           (event->pos().y()-customPlot->axisRect()->top())/(double)customPlot->axisRect()->height());
        rect.moveTopLeft(mousePoint-dragLegendOrigin);
        customPlot->axisRect()->insetLayout()->setInsetRect(0, rect);
        customPlot->replot();
    }

}

void Chart_new::mousePressSignal(QMouseEvent *event)
{
    if (customPlot->legend->selectTest(event->pos(), false) > 0)
    {
        customPlot->setInteraction(QCP::iRangeZoom,false);   // Выключаем взаимодействие удаления/приближения
        customPlot->setInteraction(QCP::iRangeDrag, false);  // Выключаем взаимодействие перетаскивания графика
        draggingLegend = true;
        // since insetRect is in axisRect coordinates (0..1), we transform the mouse position:
        QPointF mousePoint((event->pos().x()-customPlot->axisRect()->left())/(double)customPlot->axisRect()->width(),
                           (event->pos().y()-customPlot->axisRect()->top())/(double)customPlot->axisRect()->height());
        dragLegendOrigin = mousePoint-customPlot->axisRect()->insetLayout()->insetRect(0).topLeft();
    }
}

void Chart_new::mouseReleaseSignal(QMouseEvent *event)
{
    Q_UNUSED(event)
    draggingLegend = false;
    customPlot->setInteraction(QCP::iRangeZoom,true);   // Включаем взаимодействие удаления/приближения
    customPlot->setInteraction(QCP::iRangeDrag, true);  // Включаем взаимодействие перетаскивания графика
}

void Chart_new::beforeReplot()
{
    // this is to prevent the legend from stretching if the plot is stretched.
    // Since we've set the inset placement to be ipFree, the width/height of the legend
    // is also defined in axisRect coordinates (0..1) and thus would stretch.
    // This is due to change in a future release (probably QCP 2.0) since it's basically a design mistake.
    customPlot->legend->setMaximumSize(customPlot->legend->minimumOuterSizeHint());
}

