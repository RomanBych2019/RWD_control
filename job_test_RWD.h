#pragma once

#include <QMainWindow>
#include <QObject>
#include <QDialog>
#include <QTableWidget>
#include <QTimer>

#include <fstream>
#include <istream>

namespace Ui {
  class job_test;
}

class Job_test  : public QDialog
{
    Q_OBJECT

public:

    explicit Job_test(QString name, QWidget *parent);

//    void start();
    int getPeriod();
    int getTimeWork(int t, bool flag);
    bool setPeriod();
    std::vector<std::vector<int>> getSettings();

    ~Job_test() = default;

private slots:
    void on_pushButton_Addrow_job_clicked();

    void on_pushButton_Remowrow_job_clicked();

    void on_pushButton_job_save_clicked();

    void on_pushButton_job_load_clicked();

    void on_pushButton_Start_job_clicked();

    void slotTimerJob();

    void on_pushButton_Stop_job_clicked();

    void on_pushButton_Pause_job_clicked();

private:
    Ui::job_test *ui;
    uint _probe_counter_period = 0;
    int _all_time_work = 0;
    int _time_work = 0;
    int remaining_timer_test_job = 0;

    QTimer *timer_job = nullptr;

    std::vector<std::vector<int>> settings {};
    std::vector<std::vector<int> > table_to_vect(QTableWidget *tab);
    std::vector<std::vector<int>> job_start(std::vector<std::vector<int>> &settings, QTimer *timer);
    void update_progressbar_job();

Q_SIGNALS:
    void RWD_Start(int speed, int position);
    void Srop_job_RWD();
};


