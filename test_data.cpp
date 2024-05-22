#include "test_data.h"
#include "QDebug"

TestData::TestData()
{
}

void TestData::run(std::vector<MBDATA> &mbdata, std::vector<int> &tenzodata)
{
    // запись данных в вектор для вывода на дисплей
//    float value0 = (float)(rand()) / RAND_MAX * 100.0;

    if (value0 < 105.0)
        value0 += 1.0;
    float value1 = (float)(rand()) / RAND_MAX * 120.0;
    float value2 = (float)(rand()) / RAND_MAX * 90.0;
    float value3 = (float)(rand()) / RAND_MAX * 30.0;
    float value4 = (float)(rand()) / RAND_MAX * 70.0;
    float value5 = (float)(rand()) / RAND_MAX * 100.0;
//    float value0 = 100;
//    float value1 = 120;
//    float value2 = 130;
//    float value3 = 20;
//    float value4 = 30;
//    float value5 = -100;

    mbdata.push_back({value0, value1, value2, value3, value4, value5});

//    QByteArray data = QByteArray::fromHex(QVariant("99").toByteArray());
//qDebug() << data;

//QString StringRecData = QString("%1").arg((unsigned char)data[0], 2, 16, QChar('0'));
//qDebug() << StringRecData.toInt();
           tenzodata.push_back(value5);
}
