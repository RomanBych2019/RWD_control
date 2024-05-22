#include "probe.h"
#include "QDebug"

Probe::Probe(std::vector<std::vector<int> > setting)
{
    _setings = setting;
    for (auto &t : _setings)
        _all_time_work +=t.at(2);
}


int Probe::getPeriod()
{
    return _probe_counter_period;
}

int Probe::getTimeWork(int t, bool flag)
{
    int time = 0;
    for ( uint i = 0; i < _probe_counter_period; i++)
        time+= _setings.at(i).at(2);
    if (flag)
        time += _setings.back().at(2);

//    qDebug() << _probe_counter_period << _all_time_work << time << t/60000.0;

    return 100 * (1.0 * time - t/60000.0 ) / _all_time_work;
}

bool Probe::setPeriod()
{
    if (_probe_counter_period < _setings.size() - 1)
    {
        _probe_counter_period++;
        return false;
    }
    return true;
}

std::vector<std::vector<int>> Probe::getSettings()
{
    return _setings;
}


