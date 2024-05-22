#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QLabel>
#include <QMainWindow>
#include <QSerialPort>
#include <QModbusDataUnit>
#include <fstream>
#include <istream>
#include <map>

#include "settingsdialog.h"
#include "chart_new.h"
#include "alarmwindow.h"
#include "soundplayer.h"
#include "dialog_report.h"

#include "test_data.h"
#include "probe.h"

#include <LimeReport>
QT_BEGIN_NAMESPACE

class QModbusClient;
class QModbusReply;

namespace Ui {
class MainWindow;
class SettingsDialog;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:

    // режимы работы
    enum MODE {
        SAVE,
        TIMER,
        PROBE
    };

    quint8 SERVER_ADDRESS = 16;
    const quint16 START_ADDRESS = 288;
    const quint16 AMOUNT = 15;
    const QString TIME_FORMAT = "dd.MM.yyyy hh:mm:ss.zzz";
    const QString TIME_FORMAT_DISPLAY = "dd.MM.yyyy hh:mm:ss";
    const int TIME_WAIT_START = 30000; //   задержка перед стартом таймера паузы в режиме probe

    quint16  PERIOD = 100;

    quint64 t{};

    bool averaging = true; //флаг включения усреднения графика
    bool probe_pause = false; // флаг ручной паузы
    float mode = MODE::SAVE;

    std::vector<MBDATA> mbdata_display{}; // данные для отображения на дисплее
    std::vector<MBDATA>  mb110data{}; // данные для записи МВ110
    std::vector<int>  tenzodata{}; // данные для записи Тензо-М
    MBDATA max_volume = {0.0, 0.0, 0.0, -40.0, -40.0, 0.0};   //максимальное значение датчиков
    MBDATA min_volume = {0.0, 0.0, 0.0, -40.0, -40.0, 0.0};   //минимальное значение датчиков
    std::map<QDateTime, QVector<float>>  log_data{}; // данные для записи в лог
    std::vector<int> tenzo{}; // данные для отображения на дисплее веса
//    std::vector<std::vector<int>> probe_setting{}; // параметры тестового задания [давление (атм), температура (С), период (мин)]
//    int probe_counter_period = 0;  // счетчик выполняемого периода

    float max_volume_w = 0;
    float min_volume_w = 0;
    bool flag_end = false; // флаг последнего периода
    int remaining_timer_test_duration = 0;
    QDateTime timeStartTimer{};

    Chart_new *chart;

    Ui::MainWindow *m_ui = nullptr;
    SettingsDialog *m_settings_mb110 = nullptr;
    SettingsDialog *m_settings_tenzo = nullptr;
    QLabel *m_status = nullptr;
    QSerialPort *m_serial = nullptr;
    QSerialPort *m_serial_tenzo = nullptr;
    Alarmwindow *alarm_window = nullptr;
    LimeReport::ReportEngine m_report;

    Dialog_report *dialog_report = nullptr;

    QModbusClient *modbusDevice = nullptr;
    QModbusDataUnit readRequest() const;
    QModbusDataUnit writeRequest() const;
    QTimer *timer_modbus_connect;
    QTimer *timer_display_update;
//    QTimer *timer_chart_update;
    QTimer *timer_test_chart;
    QTimer *timer_test_duration;
    QTimer *timer_tenzo_update;
    QTimer *timer_save_for_log;
    QTimer *timer_probe; // таймер обновления данных при работе по заданию
    QTimer *timer_wait_start; // таймер задержки пуска таймера тестирования при работе по таблице proba


    SoundPlayer *sound;

    TestData test_data;
    Probe *probe = nullptr;

    QRandomGenerator generator;

    void init();
    void initActionsConnections();
    void connecMB();
    QString mbregistr_To_String(quint16 v0, quint16 v1);
    float mbregistr_To_float(quint16 v0, quint16 v1);
    bool saveResult(std::map<QDateTime, QVector<float>>  &mbdata, bool autoSave);
    std::map<QDateTime, QVector<float>> loadTable(QString &name);
    void updateMax(MBDATA max_volume);
    void updateMin(MBDATA min_volume);

    void on_pushButton_Save_clicked();
    void on_pushButton_Load_clicked();

    void start_Timer(int period);
    void stop_Timer();
    void clear_data_display();
    void create_data_report(std::map<QDateTime, QVector<float>>  *log_data);

    std::vector<std::vector<int>> table_to_vect(QTableWidget *tab);

private slots:

    void openSerialPorts();
    void closeSerialPorts();
    void slotTimerConnectModbus();
    void slotTimerUpdateTenzo();
    void slotTimerDisplayUpdate();
//    void slotTimerChartUpdate();
    void slotTimerEndTest();
    void slotTestCharts();
    void slotTimerSaveForLog();
    void slotTimerProbe();
    void slotTimerWaitStart();

    void read(quint16 reg, qint16 size, QModbusClient *mbclient);
    void readReady();
    void readTenzo();
    void about();
    void on_pushButton_Start_clicked();
    void pushStop();
    void pushStart();

    void resetAlarm();
    void on_pushButton_startTimer_clicked();
    void on_pushButton_clicked();
    void on_checkBox_pr1_stateChanged(int arg1);
    void on_checkBox_pr2_stateChanged(int arg1);
    void on_checkBox_pr3_stateChanged(int arg1);
    void on_checkBox_t1_stateChanged(int arg1);
    void on_checkBox_t2_stateChanged(int arg1);

    void slotAveraging(int arg);
    void on_checkBox_weight_stateChanged(int arg1);
    //  void on_action_print();
    void on_action_print_triggered();
    void on_action_report_template_triggered();
    void on_action_triggered();
    void on_pushButton_Addrow_probe_clicked();
    void on_pushButton_Remowrow_probe_clicked();
    void on_pushButton_save_probe_clicked();
    void on_pushButton_probe_load_clicked();
    void on_pushButton_Start_probe_clicked();
    void on_pushButton_Stop_probe_clicked();
    void on_pushButton_Pause_probe_clicked();
    void on_tableWidget_probe_cellChanged(int row, int column);
};
#endif // MAINWINDOW_H
