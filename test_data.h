#pragma once
#include "chart_new.h"

class TestData
{
private:

public:
    std::vector<MBDATA> _mbdata_display{}; // данные для отображения на дисплее
    std::vector<MBDATA>  _mb110data{}; // данные для записи МВ110
    std::vector<float>  _tenzo{}; // данные для отображения на дисплее Тензо-М
    std::vector<float>  _tenzodata{}; // данные для записи Тензо-М

    float value0 = 0;

    explicit TestData();
     void run(std::vector<MBDATA> &mbdata, std::vector<int>  &tenzodata);
};

