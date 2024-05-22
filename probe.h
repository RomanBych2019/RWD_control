#pragma once

#include <QMainWindow>
#include <QObject>
#include <QDialog>

class Probe  : public QObject
{
    Q_OBJECT

public:

    Probe(std::vector<std::vector<int>> setting);

//    void start();
    int getPeriod();
    int getTimeWork(int t, bool flag);
    bool setPeriod();
    std::vector<std::vector<int>> getSettings();

    ~Probe() = default;

private:
    uint _probe_counter_period = 0;
    int _all_time_work = 0;
    int _time_work = 0;

    std::vector<std::vector<int>> _setings{};
};


