#include "mainwindow.h"
#include "alarmwindow.h"
#include "settingsdialog.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QLabel>
#include <QMessageBox>
#include <QModbusRtuSerialMaster>
#include <QStringList>
#include <QTimer>
#include <string.h>
#include "limreport.h"

//#define TEST

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_ui(new Ui::MainWindow),
      m_settings_mb110(new SettingsDialog),
      m_settings_tenzo(new SettingsDialog), m_status(new QLabel),
      m_serial(new QSerialPort(this)),
      m_serial_tenzo(new QSerialPort(this)),
      modbusDevice(nullptr)

{
    m_ui->setupUi(this);
    setWindowTitle("Стенд опрессовки и усилия");

    timer_modbus_connect = new QTimer();
    timer_display_update = new QTimer();
    timer_test_duration = new QTimer();
    timer_tenzo_update = new QTimer();
    timer_save_for_log = new QTimer();
    timer_wait_start = new QTimer();

    sound = new SoundPlayer();
    dialog_report = new Dialog_report(nullptr);

    timer_display_update->start(1000);

    m_ui->statusbar->addWidget(m_status);

    chart = new Chart_new();
    // первоначальная настройка интерфейса
    m_ui->verticalLayout_chart->addWidget(chart);

    m_ui->action_disconnect->setEnabled(false);
    m_ui->pushButton_Start->setEnabled(false);

    m_ui->action_disconect_tenzo->setEnabled(false);

    m_ui->label_Pressure_1->setVisible(m_ui->checkBox_pr1->checkState());
    m_ui->label_max_pres1->setVisible(m_ui->checkBox_pr1->isChecked());
    m_ui->label_min_pres1->setVisible(m_ui->checkBox_pr1->isChecked());

    m_ui->label_Pressure_2->setVisible(m_ui->checkBox_pr2->checkState());
    m_ui->label_max_pres2->setVisible(m_ui->checkBox_pr2->isChecked());
    m_ui->label_min_pres2->setVisible(m_ui->checkBox_pr2->isChecked());

    m_ui->label_Pressure_3->setVisible(m_ui->checkBox_pr3->checkState());
    m_ui->label_max_pres3->setVisible(m_ui->checkBox_pr3->isChecked());
    m_ui->label_min_pres3->setVisible(m_ui->checkBox_pr3->isChecked());

    m_ui->label_Temperature_1->setVisible(m_ui->checkBox_t1->checkState());
    m_ui->label_max_temper1->setVisible(m_ui->checkBox_t1->isChecked());
    m_ui->label_min_temper1->setVisible(m_ui->checkBox_t1->isChecked());

    m_ui->label_Temperature_2->setVisible(m_ui->checkBox_t2->checkState());
    m_ui->label_max_temper2->setVisible(m_ui->checkBox_t2->isChecked());
    m_ui->label_min_temper2->setVisible(m_ui->checkBox_t2->isChecked());

    m_ui->label_weight->setVisible(m_ui->checkBox_weight->checkState());
    m_ui->label_max_weight->setVisible(m_ui->checkBox_weight->isChecked());
    m_ui->label_min_weight->setVisible(m_ui->checkBox_weight->isChecked());

#ifdef TEST
    timer_test_chart = new QTimer();
    timer_test_chart->start(500);
#endif

    timer_probe = new QTimer();
    m_ui->pushButton_Start_probe->setEnabled(false);

    initActionsConnections();

    {
        QStringList headers{"№ P", "P, бар", "t, мин"};
        m_ui->tableWidget_probe->setColumnCount(3);
        m_ui->tableWidget_probe->setShowGrid(true);
        m_ui->tableWidget_probe->setHorizontalHeaderLabels(headers);
        m_ui->tableWidget_probe->setColumnWidth(0, 50);
        m_ui->tableWidget_probe->setColumnWidth(1, 100);
        m_ui->tableWidget_probe->horizontalHeader()->setStretchLastSection(true);
    }

    {
        QStringList headers{"Δt, мин", "ΔP1, бар", "ΔP2, бар", "ΔPг, бар"};
        m_ui->tableWidget_Result->setColumnCount(4);
        m_ui->tableWidget_Result->setShowGrid(true);
        m_ui->tableWidget_Result->setColumnWidth(0, 70);
        m_ui->tableWidget_Result->setColumnWidth(1, 80);
        m_ui->tableWidget_Result->setColumnWidth(2, 80);
        m_ui->tableWidget_Result->setColumnWidth(3, 80);
        m_ui->tableWidget_Result->horizontalHeader()->setStretchLastSection(true);
        m_ui->tableWidget_Result->setHorizontalHeaderLabels(headers);
        m_ui->tableWidget_Result->setEditTriggers(QAbstractItemView::NoEditTriggers);
    }
}

MainWindow::~MainWindow() { delete m_ui; }

void MainWindow::init() {
    modbusDevice = new QModbusRtuSerialMaster(this);
    connect(modbusDevice, &QModbusClient::errorOccurred,
            [this](QModbusDevice::Error) {
        statusBar()->showMessage(modbusDevice->errorString(), 10000);
    });
}

void MainWindow::openSerialPorts() {

    init();

    const SettingsDialog::Settings p = m_settings_mb110->settings();
    m_serial->setPortName(p.name);
    m_serial->setBaudRate(p.baudRate);
    m_serial->setDataBits(p.dataBits);
    m_serial->setParity(p.parity);
    m_serial->setStopBits(p.stopBits);
    m_serial->setFlowControl(p.flowControl);

    SERVER_ADDRESS = p.adrres_MB_slave;
    PERIOD = p.period;

    if (p.name == p.name_Tenzo) {
        statusBar()->showMessage(tr("Com-порт не выбран. Настройте подключение"), 10000);
        return;
    }

    if (p.name != "Not connected") {
        m_serial->open(QIODevice::ReadWrite);
        timer_modbus_connect->start(PERIOD);
    }

    m_serial_tenzo->setPortName(p.name_Tenzo);
    m_serial_tenzo->setBaudRate(p.baudRate);
    m_serial_tenzo->setDataBits(p.dataBits);
    m_serial_tenzo->setParity(p.parity);
    m_serial_tenzo->setStopBits(p.stopBits);
    m_serial_tenzo->setFlowControl(p.flowControl);

    if (p.name_Tenzo != "Not connected") {
        m_serial_tenzo->open(QIODevice::ReadWrite);
        timer_tenzo_update->start(PERIOD);
    }

    m_ui->pushButton_Start->setEnabled(true);
    m_ui->action_connect->setEnabled(false);
    m_ui->action_set_mb110->setEnabled(false);
    m_ui->action_disconnect->setEnabled(true);

    m_ui->groupBox_P1->setVisible(p.pressure_1);
    m_ui->checkBox_pr1->setVisible(p.pressure_1);

    m_ui->groupBox_P2->setVisible(p.pressure_2);
    m_ui->checkBox_pr2->setVisible(p.pressure_2);

    m_ui->groupBox_P3->setVisible(p.pressure_3);
    m_ui->checkBox_pr3->setVisible(p.pressure_3);

    m_ui->groupBox_T1->setVisible(p.temper_1);
    m_ui->checkBox_t1->setVisible(p.temper_1);

    m_ui->groupBox_T2->setVisible(p.temper_2);
    m_ui->checkBox_t2->setVisible(p.temper_2);

    m_ui->label_period->setText(QString::number(PERIOD));

    m_ui->groupBox_probe->setEnabled(true);
    m_ui->pushButton_Start_probe->setEnabled(true);
}

void MainWindow::closeSerialPorts() {
    if (m_serial->isOpen())
        m_serial->close();
    if (m_serial_tenzo->isOpen())
        m_serial_tenzo->close();

    m_ui->action_connect->setEnabled(true);
    m_ui->action_disconnect->setEnabled(false);
    m_ui->action_set_mb110->setEnabled(true);
    statusBar()->showMessage(tr("Disconnected"), 10000);
    timer_modbus_connect->stop();
    timer_tenzo_update->stop();

    delete modbusDevice;
    modbusDevice = nullptr;

    m_ui->pushButton_Start->setEnabled(false);
    m_ui->pushButton_Start->setStyleSheet("background-color:; color:");

    m_ui->pushButton_startTimer->setEnabled(false);
    m_ui->spinBox__duration_test->setEnabled(false);
    m_ui->groupBox_probe->setEnabled(false);
//    on_pushButton_Stop_probe_clicked();
    m_ui->pushButton_Start_probe->setEnabled(false);
}

void MainWindow::slotTimerProbe()
{
    int press = 0;
    switch (probe->getSettings().at(probe->getPeriod()).at(0)) {
    case 1:
        press = m_ui->label_Pressure_1->text().toInt();
        break;
    case 2:
        press = m_ui->label_Pressure_2->text().toInt();
        break;
    case 3:
        press = m_ui->label_Pressure_3->text().toInt();
        break;
    default:
        break;
    }

    if (press >= probe->getSettings().at(probe->getPeriod()).at(1))
    {
        if (!timer_test_duration->isActive()){
            if (!flag_end)
                if (probe->getSettings().at(probe->getPeriod()).at(2)) {
                    if (!timer_wait_start->isActive() && !probe_pause)
                        timer_wait_start->start(TIME_WAIT_START);
                    m_ui->spinBox__duration_test->setValue(probe->getSettings().at(probe->getPeriod()).at(2));
                }
            m_ui->pushButton_startTimer->setChecked(true);
        }
    }
    m_ui->progressBar_probe->setValue(probe->getTimeWork(timer_test_duration->remainingTime(), flag_end));
}

void MainWindow::slotTimerWaitStart()
{
    start_Timer(probe->getSettings().at(probe->getPeriod()).at(2) * 60000);
    flag_end = probe->setPeriod();
    timer_wait_start->stop();
}

void MainWindow::connecMB() {
    if (!modbusDevice)
        return;

    if (m_serial->isOpen())
        m_serial->close();

    if (modbusDevice->state() != QModbusDevice::ConnectedState) {
        modbusDevice->setConnectionParameter(QModbusDevice::SerialPortNameParameter, m_serial->portName());
        modbusDevice->setConnectionParameter(QModbusDevice::SerialParityParameter, m_serial->parity());
        modbusDevice->setConnectionParameter(QModbusDevice::SerialBaudRateParameter, m_serial->baudRate());
        modbusDevice->setConnectionParameter(QModbusDevice::SerialDataBitsParameter, m_serial->dataBits());
        modbusDevice->setConnectionParameter(QModbusDevice::SerialStopBitsParameter, m_serial->stopBits());
        modbusDevice->setTimeout(90);
        modbusDevice->setNumberOfRetries(1);

        if (!modbusDevice->connectDevice()) {
            statusBar()->showMessage(tr("Connect failed: ") + modbusDevice->errorString(), 10000);
        }
    }
}

void MainWindow::about() {
    QMessageBox::about(this, tr("Стенд опрессовки"), tr(""));
}

void MainWindow::initActionsConnections() {
    connect(m_ui->action_connect, &QAction::triggered, this, &MainWindow::openSerialPorts);
    connect(m_ui->action_disconnect, &QAction::triggered, this, &MainWindow::closeSerialPorts);
    connect(m_ui->action_quit, &QAction::triggered, this, &MainWindow::close);
    connect(m_ui->action_set_mb110, &QAction::triggered, m_settings_mb110, &SettingsDialog::show);
    connect(m_ui->action_set_tenzo, &QAction::triggered, m_settings_tenzo, &SettingsDialog::show);
    connect(m_ui->action_about, &QAction::triggered, this, &MainWindow::about);
    connect(timer_modbus_connect, SIGNAL(timeout()), this, SLOT(slotTimerConnectModbus()));
    connect(timer_tenzo_update, SIGNAL(timeout()), this, SLOT(slotTimerUpdateTenzo()));
    connect(timer_display_update, SIGNAL(timeout()), this, SLOT(slotTimerDisplayUpdate()));
    connect(timer_test_duration, SIGNAL(timeout()), this, SLOT(slotTimerEndTest()));
    connect(timer_save_for_log, SIGNAL(timeout()), this, SLOT(slotTimerSaveForLog()));
    connect(m_ui->action_save, &QAction::triggered, this, &MainWindow::on_pushButton_Save_clicked);
    connect(m_ui->action_load, &QAction::triggered, this, &MainWindow::on_pushButton_Load_clicked);
    connect(chart, SIGNAL(isAveraging(int)), this, SLOT(slotAveraging(int)));
    connect(m_serial_tenzo, SIGNAL(readyRead()), this, SLOT(readTenzo()));
    connect(dialog_report, SIGNAL(press_ok()), this, SLOT(on_action_triggered()));
    connect(timer_probe, SIGNAL(timeout()), this, SLOT(slotTimerProbe()));
    connect(timer_wait_start, SIGNAL(timeout()), this, SLOT(slotTimerWaitStart()));

#ifdef TEST
    connect(timer_test_chart, SIGNAL(timeout()), this, SLOT(slotTestCharts()));
#endif
}

/*  запрос данных от МВ100 (Modbus) */
void MainWindow::slotTimerConnectModbus() {
    connecMB();
    if (modbusDevice->state() == QModbusDevice::ConnectedState) {
        read(START_ADDRESS, AMOUNT, modbusDevice);
    } else {
        statusBar()->showMessage(
                    tr("Connect failed: ") + modbusDevice->errorString(), 10000);
    }
}

/* получение данных по Modbus   */
void MainWindow::read(quint16 reg, qint16 size, QModbusClient *mbclient) {
    if (!mbclient)
        return;
    statusBar()->clearMessage();

    if (auto *lastRequest = mbclient->sendReadRequest(
                QModbusDataUnit(QModbusDataUnit::HoldingRegisters, reg, size),
                SERVER_ADDRESS)) {
        if (!lastRequest->isFinished())
            connect(lastRequest, &QModbusReply::finished, this,
                    &MainWindow::readReady);
        else
            delete lastRequest; // broadcast replies return immediately
    } else {
        statusBar()->showMessage(tr("Read error: ") + modbusDevice->errorString(),
                                 10000);
    }
}

/*  обработка полученных по Modbus данных   */
void MainWindow::readReady() {
    auto lastRequest = qobject_cast<QModbusReply *>(sender());
    if (!lastRequest){
        return;
    }

    if (lastRequest->error() == QModbusDevice::NoError) {
        const QModbusDataUnit unit = lastRequest->result();

        //      for (uint i = 0; i < unit.valueCount(); i++) {
        //          const QString entry = tr("Address: %1, Value:
        //          %2").arg(unit.startAddress() + i)
        //              .arg(QString::number(unit.value(i)));
        //        }'х

        // запись данных в вектор для вывода на дисплей
        mbdata_display.push_back(
                    {mbregistr_To_float(unit.value(0), unit.value(1)),
                     mbregistr_To_float(unit.value(3), unit.value(4)),
                     mbregistr_To_float(unit.value(6), unit.value(7)),
                     mbregistr_To_float(unit.value(9), unit.value(10)),
                     mbregistr_To_float(unit.value(12), unit.value(13)), 0.0});

        if (m_ui->pushButton_Start->text() == "СТОП") {
            mb110data.push_back({mbdata_display.back().p1, mbdata_display.back().p2,
                                 mbdata_display.back().p3, mbdata_display.back().t1,
                                 mbdata_display.back().t2, 0.0});
        }
    } else if (lastRequest->error() == QModbusDevice::ProtocolError) {
        statusBar()->showMessage(
                    tr("Read response error: %1 (Mobus exception: 0x%2)")
                    .arg(lastRequest->errorString())
                    .arg(lastRequest->rawResult().exceptionCode(), -1, 16),
                    10000);
    } else {
        statusBar()->showMessage(tr("Read response error: %1 (code: 0x%2)")
                                 .arg(lastRequest->errorString())
                                 .arg(lastRequest->error(), -1, 16),
                                 10000);
    }

    lastRequest->deleteLater();

    //    if (m_ui->checkBox_weight->isEnabled())
    //        slotTimerUpdateTenzo(); // запрос данных от Тензо-М
}

//  запрос данных от Тензо датчика веса.
//  Полное описание протокола https://www.tenso-m.ru/pdf/Protocol_Tenso-M.pdf
void MainWindow::slotTimerUpdateTenzo() {
    if (!m_ui->checkBox_weight->isEnabled())
        return;

    QByteArray data;
    data[0] = 0xff;
    data[1] = 0x10;
    data[2] = 0xc3;
    data[3] = 0xd0;
    data[4] = 0xff;
    data[5] = 0xff;

    //    modbusDevice->disconnectDevice();
    //    if (m_serial->isOpen())
    //        m_serial->close();
    //    m_serial->open(QIODevice::ReadWrite);

    if (m_serial_tenzo->isOpen()) {
        m_serial_tenzo->write(data, 6);
    } else {
        statusBar()->showMessage(tr("Port Tenzo closed"), 10000);
    }
    if (tenzodata.empty()){
        statusBar()->showMessage(tr("Read tenzo: not connected"), 10000);
    }
}

// обработка данных от Тензо датчика
void MainWindow::readTenzo() {
    QByteArray data = m_serial_tenzo->readAll();
    //    qDebug() << data;
    if (data.size() == 10) {
        if (static_cast<uint8_t>(data[0]) == 0xff) {

            QString tmp{};
            tmp += QString("%1").arg((unsigned char)data[5], 2, 16, QChar('0'));
            tmp += QString("%1").arg((unsigned char)data[4], 2, 16, QChar('0'));
            tmp += QString("%1").arg((unsigned char)data[3], 2, 16, QChar('0'));

            int w = tmp.toInt();
            w *= data[6] & 0x80 ? -1 : 1;

            tenzo.push_back(w);
        }

        if (m_ui->pushButton_Start->text() == "СТОП") {
            tenzodata.push_back(tenzo.back());
        }
    }
}

// обновление данных на дисплее
void MainWindow::slotTimerDisplayUpdate() {
    // вычисление среднего
    float average_p1 = 0.0;
    float average_p2 = 0.0;
    float average_p3 = 0.0;
    float average_t1 = 0.0;
    float average_t2 = 0.0;
    float average_w = 0.0;

    // данные от МВ110
    if (!mbdata_display.empty()) {
        for (auto d : mbdata_display) {
            average_p1 += d.p1;
            average_p2 += d.p2;
            average_p3 += d.p3;
            average_t1 += d.t1;
            average_t2 += d.t2;
        }

        average_p1 /= mbdata_display.size();
        average_p2 /= mbdata_display.size();
        average_p3 /= mbdata_display.size();
        average_t1 /= mbdata_display.size();
        average_t2 /= mbdata_display.size();

        if (m_ui->groupBox_P1->isEnabled())
            m_ui->label_Pressure_1->setText(QString::number(average_p1, 'f', 0));
        else
            m_ui->label_Pressure_1->setText("");

        if (m_ui->groupBox_P2->isEnabled())
            m_ui->label_Pressure_2->setText(QString::number(average_p2, 'f', 0));
        else
            m_ui->label_Pressure_2->setText("");

        if (m_ui->groupBox_P3->isEnabled())
            m_ui->label_Pressure_3->setText(QString::number(average_p3, 'f', 0));
        else
            m_ui->label_Pressure_3->setText("");

        if (m_ui->groupBox_T1->isEnabled())
            m_ui->label_Temperature_1->setText(QString::number(average_t1, 'f', 1));
        else
            m_ui->label_Temperature_1->setText("");

        if (m_ui->groupBox_T2->isEnabled())
            m_ui->label_Temperature_2->setText(QString::number(average_t2, 'f', 1));
        else
            m_ui->label_Temperature_2->setText("");
        if (m_ui->pushButton_Start->text() == "СТОП") {
            // определение максимального значения во время теста
            max_volume.p1 = std::max(max_volume.p1, mbdata_display.back().p1);
            max_volume.p2 = std::max(max_volume.p2, mbdata_display.back().p2);
            max_volume.p3 = std::max(max_volume.p3, mbdata_display.back().p3);
            max_volume.t1 = std::max(max_volume.t1, mbdata_display.back().t1);
            max_volume.t2 = std::max(max_volume.t2, mbdata_display.back().t2);

            // определение минимального значения во время теста
            min_volume.p1 = std::min(min_volume.p1, mbdata_display.back().p1);
            min_volume.p2 = std::min(min_volume.p2, mbdata_display.back().p2);
            min_volume.p3 = std::min(min_volume.p3, mbdata_display.back().p3);
            min_volume.t1 = std::min(min_volume.t1, mbdata_display.back().t1);
            min_volume.t2 = std::min(min_volume.t2, mbdata_display.back().t2);
        }
    }

    // Данные от Тензо-М
    if (!tenzo.empty()) {
        for (auto d : tenzo) {
            average_w += d;
        }
        average_w /= tenzo.size();

        if (m_ui->groupBox_weight->isEnabled()) {
            m_ui->label_weight->setText(QString::number(average_w, 'f', 0));
//            m_ui->label_14->setText(average_w > 0 ? "<> кг" : ">< кг");
        } else
            m_ui->label_weight->setText("");
        if (m_ui->pushButton_Start->text() == "СТОП") {
            max_volume.w = std::max(max_volume_w, static_cast<float>(tenzo.back()));
            min_volume.w = std::min(min_volume_w, static_cast<float>(tenzo.back()));
        }
    }

    if (m_ui->pushButton_Start->text() == "СТОП") {
        if (!mbdata_display.empty()) {
            if (averaging) // включен флаг усреднения
            {
                chart->update({average_p1, average_p2, average_p3, average_t1,
                               average_t2, average_w},
                              QDateTime::currentDateTime());
            } else {
                chart->update({mbdata_display.back().p1, mbdata_display.back().p2,
                               mbdata_display.back().p3, mbdata_display.back().t1,
                               mbdata_display.back().t2,
                               tenzo.empty() ? NAN : static_cast<float>(std::round(tenzo.back()))},
                              QDateTime::currentDateTime());
            }
        }
        else if (!tenzo.empty()) {
            if (averaging) // включен флаг усреднения
            {
                chart->update({NAN, NAN, NAN, NAN,
                               NAN, average_w},
                              QDateTime::currentDateTime());
            } else {
                chart->update({NAN, NAN,
                               NAN, NAN,
                               NAN,
                               tenzo.empty() ? NAN : static_cast<float>(std::round(tenzo.back()))},
                              QDateTime::currentDateTime());
            }
        }

        QDateTime timestamp = QDateTime::currentDateTime();
        QDateTime timestart = QDateTime::fromString(
                    m_ui->label_time_start->text(), TIME_FORMAT_DISPLAY);
        if (timestamp.isValid() && timestart.isValid()) {
            QDateTime interval = QDateTime::fromMSecsSinceEpoch(
                        timestamp.toMSecsSinceEpoch() - timestart.toMSecsSinceEpoch());
            interval = interval.addSecs(-3600 * 3);
            m_ui->label_duration->setText(interval.toString("hh:mm:ss"));

            // обновление данных максимумов на дисплее
            updateMax(max_volume);
            // обновление данных минимумов на дисплее
            updateMin(min_volume);
        }
    }

    tenzo.clear();
    mbdata_display.clear();

    // обновление обратного отсчета таймера
    if (timer_test_duration->isActive()) {
        m_ui->label_timer_end->setText(
                    QDateTime::fromMSecsSinceEpoch(timer_test_duration->remainingTime())
                    .toString("mm:ss"));
    }
}

// функция для тестирования
void MainWindow::slotTestCharts() {

    //    qDebug() << QDateTime::currentDateTime().toMSecsSinceEpoch() - t;
    t = QDateTime::currentDateTime().toMSecsSinceEpoch();


//    if (!timer_test_duration->isActive())
        test_data.run(mb110data, tenzo);

    if (mb110data.empty() || tenzo.empty())
        return;

    std::copy(mb110data.begin(), mb110data.end(), std::back_inserter(mbdata_display));
    std::copy(tenzo.begin(), tenzo.end(), std::back_inserter(tenzodata));

    if (m_ui->pushButton_Start->text() == "СТОП") {

        // определение минимального значения за время теста
        min_volume.p1 = std::min(min_volume.p1, mb110data.back().p1);
        min_volume.p2 = std::min(min_volume.p2, mb110data.back().p2);
        min_volume.p3 = std::min(min_volume.p3, mb110data.back().p3);
        min_volume.t1 = std::min(min_volume.t1, mb110data.back().t1);
        min_volume.t2 = std::min(min_volume.t2, mb110data.back().t2);
        min_volume.w = std::min(min_volume.w, static_cast<float>(tenzo.back()));

        // определение максимального значения за время теста
        max_volume.p1 = std::max(max_volume.p1, mb110data.back().p1);
        max_volume.p2 = std::max(max_volume.p2, mb110data.back().p2);
        max_volume.p3 = std::max(max_volume.p3, mb110data.back().p3);
        max_volume.t1 = std::max(max_volume.t1, mb110data.back().t1);
        max_volume.t2 = std::max(max_volume.t2, mb110data.back().t2);
        max_volume.w = std::max(max_volume.w, static_cast<float>(tenzo.back()));
    }

    mb110data.clear();
    tenzo.clear();
}

void MainWindow::slotTimerSaveForLog() {
    QDateTime timestamp = QDateTime::currentDateTime();
    if (mb110data.size()) {
        log_data[timestamp] = {mb110data.back().p1, mb110data.back().p2, mb110data.back().p3, mb110data.back().t1, mb110data.back().t2};
        if (tenzodata.size())
            log_data[timestamp].push_back(tenzodata.back());
        else
            log_data[timestamp].push_back(NAN);
        log_data[timestamp].push_back(mode);
    } else if (tenzodata.size()) {
        log_data[timestamp] = {NAN, NAN, NAN, NAN, NAN};
        log_data[timestamp].push_back(tenzodata.back());
        log_data[timestamp].push_back(mode);
    }
}

QString MainWindow::mbregistr_To_String(quint16 v0, quint16 v1) {
    quint16 valBuf[2] = {v1, v0};
    float res = *(float *)valBuf;
    return QString::number(res, 'f', 1);
}

float MainWindow::mbregistr_To_float(quint16 v0, quint16 v1) {
    quint16 valBuf[2] = {v1, v0};
    float res = *(float *)valBuf;
    return res;
}

void MainWindow::on_pushButton_Start_clicked() {
    if (m_ui->pushButton_Start->text() == "СТАРТ")
        pushStart();
    else
        pushStop();
}

void MainWindow::pushStop() {
    mode = MODE::SAVE;
    QFont font = m_ui->pushButton_Start->font();
    font.setBold(false);
    m_ui->pushButton_Start->setFont(font);
    m_ui->pushButton_Start->setText("СТАРТ");

    if (timer_test_duration->isActive())
        stop_Timer();

    timer_save_for_log->stop();

    m_ui->pushButton_startTimer->setEnabled(false);
    m_ui->spinBox__duration_test->setEnabled(false);
    m_ui->menubar->setEnabled(true);

    // Сохранение бекапа
    saveResult(log_data, true);

    m_ui->groupBox_probe->setEnabled(true);
    m_ui->pushButton_Start_probe->setEnabled(true);}


void MainWindow::pushStart() {

    log_data.clear();

    // первоначальная настройка интерфейса
    m_ui->verticalLayout_chart->addWidget(chart);

    mode = MODE::SAVE;
    m_ui->verticalLayout_chart->setEnabled(true);

    m_ui->pushButton_startTimer->setEnabled(true);
    m_ui->spinBox__duration_test->setEnabled(true);

    m_ui->menubar->setEnabled(false);

    // обнуление максимального значения
    max_volume = {0.0, 0.0, 0.0, -40.0, -40.0, -10000.0};
    min_volume = {1000.0, 1000.0, 1000.0, 1000.0, 1000.0, 10000.0};

    clear_data_display();

    // Установка времени начала тестирирования
    QDateTime timestamp = QDateTime::currentDateTime();
    m_ui->label_time_start->setText(timestamp.toString(TIME_FORMAT_DISPLAY));

    QFont font = m_ui->pushButton_Start->font();
    font.setBold(true);
    m_ui->pushButton_Start->setFont(font);
    m_ui->pushButton_Start->setText("СТОП");

    // запуск таймера для записи данных  в лог-файл
    timer_save_for_log->start(50);

    m_ui->groupBox_probe->setEnabled(false);
    m_ui->pushButton_Start_probe->setEnabled(false);
}

/*  сохранение результата  */
bool MainWindow::saveResult(std::map<QDateTime, QVector<float>> &data,
                            bool autoSave = false) {
    QDateTime timestamp = QDateTime::currentDateTime();
    QString name = timestamp.toString("dd.MM.yyyy_hh.mm");
    QString fileName{};
    if (autoSave) {
        fileName = "autosave/" + timestamp.toString("dd.MM.yyyy_hh.mm") + "_test_" +
                chart->getName() + ".bak";
    } else {
        name = "log/CSV/" + timestamp.toString("dd.MM.yyyy_hh.mm") + "_test_" +
                chart->getName();
        fileName = QFileDialog::getSaveFileName(this, tr("Сохранить тест"), name,
                                                "CSV(*.csv);;All Files (*.*)");
        if (fileName.isNull()) {
            return false;
        }
    }

    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);

    QString str =
            "Time\tP1(bar)\tP2(bar)\tP3(bar)\tT1(°C)\tT2(°C)\tW(kg)\tmode\n";

    std::ofstream output(fileName.toLocal8Bit().constData());
    output << str.toStdString();

    QString out{};

    for (const auto &[date, vec_value] : data) {
        out += date.toString(TIME_FORMAT) + "\t";
        for (const auto data : vec_value) {
            out += QString::number(data) + "\t";
        }
        out += "\n";
    }
    output << out.toStdString();
    return true;
}

/*  парсинг загруженой таблицы *.csv  */
std::map<QDateTime, QVector<float>> MainWindow::loadTable(QString &name) {
    std::map<QDateTime, QVector<float>> tabl;
    char c = {};
    QString tmp_str{};
    bool flag_date = true;
    QDateTime tmp_date{};

    std::fstream input(name.toLocal8Bit().constData());
    while (c != '\n')
        input.get(c);

    while (input.get(c)) {
        if ((c == '\t' || c == ';') && flag_date) {
            tmp_date = QDateTime::fromString(tmp_str, TIME_FORMAT);
            flag_date = false;
            tmp_str = "";
        } else if (c == '\n' || c == '\t' | c == ';') {
            tabl[tmp_date].push_back(tmp_str.toFloat());
            tmp_str = "";
            if (c == '\n') {
                flag_date = true;
            }
        } else {
            tmp_str += c;
        }
    }
    return tabl;
}

/*  обновление данных максимумов */
void MainWindow::updateMax(MBDATA max_volume) {
    if (QString::number(max_volume.p1, 'f', 0) != "nan" && max_volume.p1)
        m_ui->label_max_pres1->setText(QString::number(max_volume.p1, 'f', 0) + " бар");
    if (QString::number(max_volume.p2, 'f', 0) != "nan" && max_volume.p2)
        m_ui->label_max_pres2->setText(QString::number(max_volume.p2, 'f', 0) + " бар");
    if (QString::number(max_volume.p3, 'f', 0) != "nan" && max_volume.p3)
        m_ui->label_max_pres3->setText(QString::number(max_volume.p3, 'f', 0) + " бар");
    if (QString::number(max_volume.t1, 'f', 0) != "nan" && max_volume.t1 > - 40)
        m_ui->label_max_temper1->setText(QString::number(max_volume.t1, 'f', 1) + " ˚C");
    if (QString::number(max_volume.t2, 'f', 0) != "nan" && max_volume.t2 > - 40)
        m_ui->label_max_temper2->setText(QString::number(max_volume.t2, 'f', 1) + " ˚C");
    if (QString::number(max_volume.w, 'f', 0) != "nan"  && std::abs(max_volume.w) < 10000)
        m_ui->label_max_weight->setText(QString::number(max_volume.w, 'f', 0) + " кг");
}

/*  обновление данных минимумов  */
void MainWindow::updateMin(MBDATA min_volume) {
    if (QString::number(min_volume.p1, 'f', 0) != "nan" && min_volume.p1 < 1000.0)
        m_ui->label_min_pres1->setText(QString::number(min_volume.p1, 'f', 0) + " бар");
    if (QString::number(min_volume.p2, 'f', 0) != "nan" && min_volume.p2 < 1000.0)
        m_ui->label_min_pres2->setText(QString::number(min_volume.p2, 'f', 0) + " бар");
    if (QString::number(min_volume.p3, 'f', 0) != "nan" && min_volume.p3 < 1000.0)
        m_ui->label_min_pres3->setText(QString::number(min_volume.p3, 'f', 0) + " бар");
    if (QString::number(min_volume.t1, 'f', 0) != "nan" && min_volume.t1  < 1000.0)
        m_ui->label_min_temper1->setText(QString::number(min_volume.t1, 'f', 1) + " ˚C");
    if (QString::number(min_volume.t2, 'f', 0) != "nan" && min_volume.t2  < 1000.0)
        m_ui->label_min_temper2->setText(QString::number(min_volume.t2, 'f', 1) + " ˚C");
    if (QString::number(min_volume.w, 'f', 0) != "nan" && std::abs(max_volume.w) < 10000)
        m_ui->label_min_weight->setText(QString::number(min_volume.w, 'f', 0) + " кг");
}

// Старт таймера тестирования
void MainWindow::start_Timer(int period) {
    mode = MODE::TIMER;
    if (m_ui->spinBox__duration_test->value())
        timer_test_duration->start(period);

    m_ui->spinBox__duration_test->setStyleSheet(
                "background-color: Red; color: White");
    m_ui->spinBox__duration_test->setEnabled(false);
    m_ui->pushButton->setEnabled(false);
    chart->timerStart(QDateTime::currentDateTime());
    m_ui->pushButton_Pause_probe->setEnabled(true);

    timeStartTimer = QDateTime::currentDateTime();
}


void MainWindow::stop_Timer() {
    timer_test_duration->stop();

    m_ui->pushButton_startTimer->setChecked(false);
    m_ui->spinBox__duration_test->setStyleSheet(
                "background-color: Yellow; color: ");

    m_ui->spinBox__duration_test->setEnabled(true);
    m_ui->pushButton->setEnabled(true);
    m_ui->pushButton_Pause_probe->setEnabled(false);

    mode = MODE::SAVE;

    if (!sound->isMuted()) {
        sound->play();
    }

    auto tt = QDateTime::currentDateTime().toSecsSinceEpoch() -  timeStartTimer.toSecsSinceEpoch();

    alarm_window = new Alarmwindow(nullptr);
    alarm_window->setModal(true);
    alarm_window->show();
    connect(alarm_window, SIGNAL(press_ok()), this, SLOT(resetAlarm()));

    chart->timerStop();

    QString str = "Данные от датчиков не поступали";
    if (!log_data.empty()) {
        str = "Начальные значения:";

        create_data_report(&log_data);

        auto end = log_data.end();
        end--;
        dialog_report->data.pressure1EndTimer = end->second.at(0);
        dialog_report->data.pressure2EndTimer = end->second.at(1);
        dialog_report->data.temperEndTimer = end->second.at(3);

        QString _str =
                QString::number(dialog_report->data.pressure1StartTimer, 'f', 0);
        if (_str != "nan") {
            str += "\n   Давление 1:\t\t" + _str + " бар";
        }
        _str = QString::number(dialog_report->data.pressure2StartTimer, 'f', 0);
        if (_str != "nan") {
            str += "\n   Давление 2:\t\t" + _str + " бар";
        }

        str += "\nКонечные значения:";
        _str = QString::number(dialog_report->data.pressure1EndTimer, 'f', 0);
        if (_str != "nan") {
            str += "\n   Давление 1:\t\t" + _str + " бар";
        }
        _str = QString::number(dialog_report->data.pressure2EndTimer, 'f', 0);
        if (_str != "nan") {
            str += "\n   Давление 2\t\t" + _str + " бар";
        }

        str += "\nИзменение давления (Окончание  - Начало)";
        _str = QString::number(dialog_report->data.pressure1EndTimer -
                               dialog_report->data.pressure1StartTimer, 'f', 0);
        if (_str != "nan") {
            str += "\n   Давление 1:\t\t" + _str + " бар";
        }
        _str = QString::number(dialog_report->data.pressure2EndTimer -
                               dialog_report->data.pressure2StartTimer, 'f', 0);
        if (_str != "nan") {
            str += "\n   Давление 2:\t\t" + _str + " бар";
        }
    }
    alarm_window->setText(str);

    m_ui->tableWidget_Result->insertRow(m_ui->tableWidget_Result->rowCount());

    for (int i = 0; i < m_ui->tableWidget_Result->columnCount(); i++) {
        m_ui->tableWidget_Result->setItem(m_ui->tableWidget_Result->rowCount()-1, i, new QTableWidgetItem(""));
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, i)->setTextAlignment(Qt::AlignCenter);
    }

    m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 0)->setText(QDateTime::fromSecsSinceEpoch(tt).toString("mm:ss"));
    if (m_ui->checkBox_pr1->isChecked())
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 1)->setText(QString::number(dialog_report->data.pressure1EndTimer -
                                                                                                       dialog_report->data.pressure1StartTimer, 'f', 0));
    if (m_ui->checkBox_pr2->isChecked())
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 2)->setText(QString::number(dialog_report->data.pressure2EndTimer -
                                                                                                       dialog_report->data.pressure2StartTimer, 'f', 0));
    if (m_ui->checkBox_pr3->isChecked())
        m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 3)->setText(QString::number(dialog_report->data.pressure3EndTimer -
                                                                                                       dialog_report->data.pressure3StartTimer, 'f', 0));
}

// действия по окончанию тестирования по таймеру
void MainWindow::slotTimerEndTest() {

    stop_Timer();

}

// очистка данных на дисплее
void MainWindow::clear_data_display() {
    m_ui->label_max_pres1->setText("");
    m_ui->label_max_pres2->setText("");
    m_ui->label_max_pres3->setText("");
    m_ui->label_max_temper1->setText("");
    m_ui->label_max_temper2->setText("");
    m_ui->label_max_weight->setText("");

    m_ui->label_min_pres1->setText("");
    m_ui->label_min_pres2->setText("");
    m_ui->label_min_pres3->setText("");
    m_ui->label_min_temper1->setText("");
    m_ui->label_min_temper2->setText("");
    m_ui->label_min_weight->setText("");

    m_ui->label_time_start->setText("");
    m_ui->label_duration->setText("");

    // сброс графика
    chart->clear();

    // удаление таблицы Результат
    while (m_ui->tableWidget_Result->rowCount())
        m_ui->tableWidget_Result->removeRow(m_ui->tableWidget_Result->rowCount() - 1);
}


void MainWindow::on_pushButton_Save_clicked() {
    if (log_data.empty()) {
        statusBar()->showMessage(tr("Нет данных для записи"), 10000);
        return;
    }

    if (!saveResult(log_data))
        statusBar()->showMessage(tr("Error save *.csv"), 10000);
}


/*  загрузка внешнего файла и вывод графика по нему  */
void MainWindow::on_pushButton_Load_clicked() {
    QString file_name;
    file_name = QFileDialog::getOpenFileName(this, "Выбрать тест", "log/CSV/",
                                             "CSV (*.csv);; All files (*.*);");

    if (file_name.isNull()) {
        statusBar()->showMessage(tr("Файл с данными не выбран"), 10000);
        return;
    }

    std::map<QDateTime, QVector<float>> table = loadTable(file_name);

    // очистка данных на дисплее
    clear_data_display();

    if (table.empty()) {
        statusBar()->showMessage(tr("Невозможно загрузить таблицу"), 10000);
        return;
    }

    for (const auto &[date, vec_value] : table) {
        if (!date.isValid()) {
            statusBar()->showMessage(tr("Неверные даты в загруженной таблице"), 10000);
            return;
        }
    }

    m_ui->verticalLayout_chart->setEnabled(true);

    chart->setTimeStart(table.begin()->first);

    // установка начальных значений максимума и минимума
    max_volume = {0.0, 0.0, 0.0, -40.0, -40.0, -10000.0};
    min_volume = {1000.0, 1000.0, 1000.0, 1000.0, 1000.0, 10000.0};

    bool timer = false;
    quint64 start{};
    quint64 finish{};
    for (const auto &[time, data] : table) {
        chart->update({data.at(0), data.at(1), data.at(2), data.at(3), data.at(4), data.at(5)}, time);
        // определение максимального значения за время теста
        max_volume.p1 = std::max(max_volume.p1, data.at(0));
        max_volume.p2 = std::max(max_volume.p2, data.at(1));
        max_volume.p3 = std::max(max_volume.p3, data.at(2));
        max_volume.t1 = std::max(max_volume.t1, data.at(3));
        max_volume.t2 = std::max(max_volume.t2, data.at(4));
        max_volume.w = std::max(max_volume.w, data.at(5));

        // определение минимального значения за время теста
        min_volume.p1 = std::min(min_volume.p1, data.at(0));
        min_volume.p2 = std::min(min_volume.p2, data.at(1));
        min_volume.p3 = std::min(min_volume.p3, data.at(2));
        min_volume.t1 = std::min(min_volume.t1, data.at(3));
        min_volume.t2 = std::min(min_volume.t2, data.at(4));
        min_volume.w = std::min(min_volume.w, data.at(5));


        {
            if (data.at(6) == MODE::TIMER && !timer) {
                dialog_report->data.pressure1StartTimer = data.at(0);
                dialog_report->data.pressure2StartTimer = data.at(1);
                dialog_report->data.pressure3StartTimer = data.at(2);
                dialog_report->data.temperStartTimer = data.at(3);
                start = time.toSecsSinceEpoch();
            }
            if (timer && data.at(6) == MODE::SAVE) {
                dialog_report->data.pressure1EndTimer = data.at(0);
                dialog_report->data.pressure2EndTimer = data.at(1);
                dialog_report->data.pressure3EndTimer = data.at(2);
                dialog_report->data.temperEndTimer = data.at(3);
                finish = time.toSecsSinceEpoch();
                m_ui->tableWidget_Result->insertRow(m_ui->tableWidget_Result->rowCount());
                for (int i = 0; i < m_ui->tableWidget_Result->columnCount(); i++)
                    {
                    m_ui->tableWidget_Result->setItem(m_ui->tableWidget_Result->rowCount()-1, i, new QTableWidgetItem(""));
                    m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, i)->setTextAlignment(Qt::AlignCenter);
                }


            dialog_report->data.pressure1Delta = dialog_report->data.pressure1EndTimer - dialog_report->data.pressure1StartTimer;
            dialog_report->data.pressure2Delta = dialog_report->data.pressure2EndTimer - dialog_report->data.pressure2StartTimer;
            dialog_report->data.pressure3Delta = dialog_report->data.pressure3EndTimer - dialog_report->data.pressure3StartTimer;

            dialog_report->data.temperDelta = dialog_report->data.temperEndTimer - dialog_report->data.temperStartTimer;

            auto t = QDateTime::fromSecsSinceEpoch(finish - start).toString("mm:ss");;
            m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 0)->setText(t);
            m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 1)->setText(QString::number(dialog_report->data.pressure1Delta, 'f', 0));
            m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 2)->setText(QString::number(dialog_report->data.pressure2Delta, 'f', 0));
            m_ui->tableWidget_Result->item(m_ui->tableWidget_Result->rowCount()-1, 3)->setText(QString::number(dialog_report->data.pressure3Delta, 'f', 0));
            }
        }


        if (data.at(6) == MODE::TIMER) {
            if (!timer) {
                chart->timerStart(time);
                timer = true;
            }
        }
        else {
            if (timer) {
                chart->timerStop();
                timer = false;
            }
        }
    }

    updateMax(max_volume);
    updateMin(min_volume);

    create_data_report(&table);

    auto it_beg = table.begin();
    m_ui->label_time_start->setText(it_beg->first.toString(TIME_FORMAT_DISPLAY));

    auto it_end = table.end();
    it_end--;

    QDateTime interval = QDateTime::fromMSecsSinceEpoch(
                it_end->first.toMSecsSinceEpoch() - it_beg->first.toMSecsSinceEpoch());
    interval = interval.addSecs(-3600 * 3);
    m_ui->label_duration->setText(interval.toString("hh:mm:ss"));

    it_end = it_beg;
    it_end++;

    m_ui->label_period->setText(QString::number(
                                    it_end->first.toMSecsSinceEpoch() - it_beg->first.toMSecsSinceEpoch()));

    auto pos = file_name.indexOf("_test_");
    if (pos != -1) {
        QString tmp{};
        tmp = file_name.remove(0, pos + 6);
        tmp = tmp.left(tmp.length() - 4);
        chart->setName(tmp);
    }

//    chart->replot_save();
}

void MainWindow::resetAlarm() { sound->stopPlay(); }


void MainWindow::on_pushButton_startTimer_clicked() {
    if (m_ui->pushButton_startTimer->isChecked())
        start_Timer(m_ui->spinBox__duration_test->value() * 60000 + 100);
    else {
//        slotTimerEndTest();
        stop_Timer();
    }
}


void MainWindow::on_pushButton_clicked() {
    m_ui->label_timer_end->setText("");
}


void MainWindow::on_checkBox_pr1_stateChanged(int arg1) {
    m_ui->label_Pressure_1->setVisible(arg1);
    m_ui->label_min_pres1->setVisible(arg1);
    m_ui->label_max_pres1->setVisible(arg1);
}


void MainWindow::on_checkBox_pr2_stateChanged(int arg1) {
    m_ui->label_Pressure_2->setVisible(arg1);
    m_ui->label_min_pres2->setVisible(arg1);
    m_ui->label_max_pres2->setVisible(arg1);
}


void MainWindow::on_checkBox_pr3_stateChanged(int arg1) {
    m_ui->label_Pressure_3->setVisible(arg1);
    m_ui->label_min_pres3->setVisible(arg1);
    m_ui->label_max_pres3->setVisible(arg1);
}


void MainWindow::on_checkBox_t1_stateChanged(int arg1) {
    m_ui->label_Temperature_1->setVisible(arg1);
    m_ui->label_min_temper1->setVisible(arg1);
    m_ui->label_max_temper1->setVisible(arg1);
}


void MainWindow::on_checkBox_t2_stateChanged(int arg1) {
    m_ui->label_Temperature_2->setVisible(arg1);
    m_ui->label_min_temper2->setVisible(arg1);
    m_ui->label_max_temper2->setVisible(arg1);
}


void MainWindow::slotAveraging(int arg) {
    averaging = arg;
    if (arg)
        timer_display_update->setInterval(1000);
    else
        timer_display_update->setInterval(m_ui->label_period->text().toInt());
}


void MainWindow::on_checkBox_weight_stateChanged(int arg1) {
    m_ui->label_weight->setVisible(arg1);
    m_ui->label_min_weight->setVisible(arg1);
    m_ui->label_max_weight->setVisible(arg1);
}


void MainWindow::on_action_print_triggered() {
    dialog_report->setModal(true);
    dialog_report->set_prodCode(chart->getName());
    dialog_report->show();
}


void MainWindow::on_action_report_template_triggered() {
    //  Lime_report set_rep;
    //  set_rep.on_pushButton_clicked();
    LimReport *l = new LimReport;
    l->show();
}


void MainWindow::on_action_triggered() {
    LimReport *l = new LimReport;
    chart->save_image_report();
    dialog_report->data.timeDuration = m_ui->label_duration->text();
    dialog_report->data.chart_image_patch = chart->get_chart_image_patch();

    if (!log_data.empty())
        create_data_report(&log_data);

    l->setData(dialog_report->data, dialog_report->getTablePic());
    l->show();
}


// создание структуры данных для передачи в отчеты
void MainWindow::create_data_report(
        std::map<QDateTime, QVector<float>> *log_data) {

    bool flag_timer_start = false;
    QDateTime time_start = log_data->begin()->first;
    dialog_report->data.timeStart = time_start.toString(TIME_FORMAT_DISPLAY);
    dialog_report->data.pressure1Start = std::round(log_data->begin()->second.at(0));
    dialog_report->data.pressure2Start = std::round(log_data->begin()->second.at(1));
    dialog_report->data.pressure3Start = std::round(log_data->begin()->second.at(2));
    dialog_report->data.temperStart = std::round(log_data->begin()->second.at(3));
    dialog_report->data.tenzoStart = std::round(log_data->begin()->second.at(5));

    auto end = log_data->end();
    end--;
    dialog_report->data.pressure1End = std::round(end->second.at(0));
    dialog_report->data.pressure2End = std::round(end->second.at(1));
    dialog_report->data.pressure3End = std::round(end->second.at(2));
    dialog_report->data.temperEnd = std::round(end->second.at(3));
    dialog_report->data.tenzoEnd = std::round(end->second.at(5));
    dialog_report->data.timeEnd = end->first.toString(TIME_FORMAT_DISPLAY);
    QDateTime start;
    QDateTime finish;

    dialog_report->data.pressure1Max = std::round(max_volume.p1);
    dialog_report->data.pressure2Max = std::round(max_volume.p2);
    dialog_report->data.pressure3Max = std::round(max_volume.p3);
    dialog_report->data.temperMax = std::round(max_volume.t1);
    dialog_report->data.tenzoMax = std::round(max_volume.w);

    dialog_report->data.pressure1Min = std::round(min_volume.p1);
    dialog_report->data.pressure2Min = std::round(min_volume.p2);
    dialog_report->data.pressure3Min = std::round(min_volume.p3);
    dialog_report->data.temperMin = std::round(min_volume.t1);
    dialog_report->data.tenzoMin = std::round(min_volume.w);

    for (const auto &[time, data] : *log_data) {
        if (data.at(6) == MODE::TIMER && !flag_timer_start) {
            dialog_report->data.pressure1StartTimer = data.at(0);
            dialog_report->data.pressure2StartTimer = data.at(1);
            dialog_report->data.pressure3StartTimer = data.at(2);
            dialog_report->data.temperStartTimer = data.at(3);
            start = QDateTime::fromMSecsSinceEpoch(time.toMSecsSinceEpoch() - time_start.toMSecsSinceEpoch());
            start = start.addSecs(-3600 * 3);
            dialog_report->data.timeTimerStart = start.toString("hh:mm:ss");
            flag_timer_start = true;
        }
        if (flag_timer_start && data.at(6) == MODE::SAVE) {
            dialog_report->data.pressure1EndTimer = data.at(0);
            dialog_report->data.pressure2EndTimer = data.at(1);
            dialog_report->data.pressure3EndTimer = data.at(2);
            dialog_report->data.temperEndTimer = data.at(3);
            finish = QDateTime::fromMSecsSinceEpoch(time.toMSecsSinceEpoch() - time_start.toMSecsSinceEpoch());
            finish = finish.addSecs(-3600 * 3);
            dialog_report->data.timeTimerEnd = finish.toString("hh:mm:ss");
            flag_timer_start = false;
        }
    }
    dialog_report->data.pressure1Delta = dialog_report->data.pressure1EndTimer - dialog_report->data.pressure1StartTimer;
    dialog_report->data.temperDelta = dialog_report->data.temperEndTimer - dialog_report->data.temperStartTimer;

    QDateTime duration = QDateTime::fromMSecsSinceEpoch(finish.toMSecsSinceEpoch() - start.toMSecsSinceEpoch());
    duration = duration.addSecs(-3600 * 3);
    dialog_report->data.timeTimerDuration = duration.toString("hh:mm:ss");
}


std::vector<std::vector<int> > MainWindow::table_to_vect(QTableWidget *tab)
{
    std::vector<std::vector<int>> res{};
    for (auto i = 0;  i < tab->rowCount(); i++) {
        std::vector<int> tmp{};
        for (auto j = 0; j < tab->columnCount(); j++) {
            if (!m_ui->tableWidget_probe->item(i,j)->text().isEmpty())
                tmp.push_back(m_ui->tableWidget_probe->item(i,j)->text().toInt());
            else
                tmp.push_back(0);
        }
        res.push_back(tmp);
    }
    return res;
}


void MainWindow::on_pushButton_Addrow_probe_clicked()
{
    m_ui->tableWidget_probe->insertRow(m_ui->tableWidget_probe->rowCount());

    m_ui->tableWidget_probe->setItem(m_ui->tableWidget_probe->rowCount()-1, 0, new QTableWidgetItem("1"));
    m_ui->tableWidget_probe->setItem(m_ui->tableWidget_probe->rowCount()-1, 1, new QTableWidgetItem("0"));
    m_ui->tableWidget_probe->setItem(m_ui->tableWidget_probe->rowCount()-1, 2, new QTableWidgetItem("0"));

    for (auto i = 0; i < m_ui->tableWidget_probe->columnCount(); i++) {
        m_ui->tableWidget_probe->item(m_ui->tableWidget_probe->rowCount()-1, i)->setTextAlignment(Qt::AlignCenter);
    }
}


void MainWindow::on_pushButton_Remowrow_probe_clicked()
{
    m_ui->tableWidget_probe->removeRow(m_ui->tableWidget_probe->rowCount()-1);
    m_ui->lineEdit_probe_name->setText("");
}

void MainWindow::on_pushButton_save_probe_clicked()
{
    std::vector<std::vector<int>> probe_setting = table_to_vect(m_ui->tableWidget_probe);

    if (probe_setting.empty())
        return;

    QString fileName = QFileDialog::getSaveFileName(this, tr("Сохранить шаблон"), m_ui->lineEdit_probe_name->text(),
                                                    "PSV(*.psv);;All Files (*.*)");
    std::ofstream output(fileName.toLocal8Bit().constData());

    QString out{};
    for (const auto &row : probe_setting) {
        out += QString::number(row.at(0)) + "\t" + QString::number(row.at(1)) + "\t" + QString::number(row.at(2)) + "\n";
    }

    output << out.toStdString();

    QString n = fileName;
    auto pos = n.lastIndexOf("/");
    if (pos != -1) {
        QString tmp{};
        tmp = n.remove(0, pos + 1);
        tmp = tmp.left(tmp.length() - 4);
        m_ui->lineEdit_probe_name->setText(tmp);
    }

    if (probe != nullptr){
        delete probe;
        probe = nullptr;
    }
    probe = new Probe(probe_setting);
}


void MainWindow::on_pushButton_probe_load_clicked()
{
    QString file_name;
    QString tmp_str;
    std::vector<int> vec_t{};
    char c = {};

    file_name = QFileDialog::getOpenFileName(this, "Выбрать шаблон", "", "PSV (*.psv);; All files (*.*);");

    if (file_name.isNull()) {
        statusBar()->showMessage(tr("Файл с шаблоном не выбран"), 10000);
        return;
    }

    while (m_ui->tableWidget_probe->rowCount()) {
        on_pushButton_Remowrow_probe_clicked();
    }

    QString n = file_name;
    std::vector<std::vector<int>> probe_setting{};

    std::fstream input(file_name.toLocal8Bit().constData());

    while (input.get(c)) {
        if ((c == '\t' || c == ';')) {
            vec_t.push_back(tmp_str.toInt());
            tmp_str = "";
        } else if (c == '\n') {
            vec_t.push_back(tmp_str.toInt());
            probe_setting.push_back(vec_t);
            vec_t.clear();
            tmp_str = "";
        } else {
            tmp_str += c;
        }
    }

    for (uint i = 0; i < probe_setting.size(); i++) {
        m_ui->tableWidget_probe->insertRow(m_ui->tableWidget_probe->rowCount());
        for (uint j = 0; j < probe_setting.at(i).size(); j++) {
            m_ui->tableWidget_probe->setItem(i, j, new QTableWidgetItem(QString::number(probe_setting.at(i).at(j))));
            m_ui->tableWidget_probe->item(i, j)->setTextAlignment(Qt::AlignCenter);
        }
    }

    auto pos = n.lastIndexOf("/");
    if (pos != -1) {
        QString tmp{};
        tmp = n.remove(0, pos + 1);
        tmp = tmp.left(tmp.length() - 4);
        m_ui->lineEdit_probe_name->setText(tmp);
    }
}


void MainWindow::on_pushButton_Start_probe_clicked()
{
    if (probe != nullptr){
        delete probe;
        probe = nullptr;
    }
    probe_pause = false;

    if (m_ui->tableWidget_probe->rowCount() == 0)
        return;

    for (int i = 0; i < m_ui->tableWidget_probe->rowCount(); i++) {
        if (m_ui->tableWidget_probe->item(i,0)->text().toInt() < 1 || m_ui->tableWidget_probe->item(i,0)->text().toInt() > 2) {
            statusBar()->showMessage(tr("Неверный ввод номера датчика давления"), 10000);
            return;
        }
    }

//    for (int i = 0; i <  m_ui->tableWidget_probe->rowCount(); i++) {
//        m_ui->tableWidget_probe->item(i, 3)->setText("");
//    }

    flag_end = false;
    m_ui->pushButton_Start_probe->setChecked(true);

    probe = new Probe(table_to_vect(m_ui->tableWidget_probe));
    timer_probe->start(1000);

    pushStart();
    m_ui->groupBox_probe->setEnabled(false);
    m_ui->pushButton_Pause_probe->setEnabled(false);
    m_ui->pushButton_Start_probe->setEnabled(false);
    m_ui->pushButton_Start_probe->setStyleSheet(
                "background-color: Red; color: White");
    m_ui->pushButton_Stop_probe->setEnabled(true);
    m_ui->pushButton_startTimer->setEnabled(false);
    m_ui->pushButton_Start->setEnabled(false);
}


void MainWindow::on_pushButton_Stop_probe_clicked()
{
    m_ui->pushButton_Stop_probe->setEnabled(false);
//    pushStop();


//    if (timer_test_duration->isActive())
        stop_Timer();
    m_ui->pushButton_startTimer->setChecked(false);

    timer_save_for_log->stop();

    m_ui->pushButton_Start_probe->setEnabled(false);
    m_ui->pushButton_Start_probe->setStyleSheet("");
    m_ui->pushButton_Pause_probe->setEnabled(false);
    m_ui->pushButton_startTimer->setEnabled(true);
    m_ui->pushButton_Start->setEnabled(true);
    m_ui->pushButton_Start_probe->setChecked(false);

    timer_probe->stop();
    if (probe != nullptr) {
        delete probe;
        probe = nullptr;
    }
}


void MainWindow::on_pushButton_Pause_probe_clicked()
{
    if (timer_test_duration->isActive())
    {
        probe_pause = true;
        remaining_timer_test_duration = timer_test_duration->remainingTime();
        timer_test_duration->stop();
        timer_test_duration->setInterval(remaining_timer_test_duration);
        m_ui->pushButton_Pause_probe->setChecked(true);
    }
    else
    {
        probe_pause = false;
        timer_test_duration->start();
        m_ui->pushButton_Pause_probe->setChecked(false);
    }
}


void MainWindow::on_tableWidget_probe_cellChanged(int row, int column)
{
    m_ui->lineEdit_probe_name->setText("");
}

