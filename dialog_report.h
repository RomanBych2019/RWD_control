#ifndef DIALOG_REPORT_H
#define DIALOG_REPORT_H

#include <QDialog>
#include <QTableWidget>

namespace Ui {
  class Dialog_report;
}

class Dialog_report : public QDialog
{
  Q_OBJECT

public:
  explicit Dialog_report(QWidget *parent = nullptr);

    QTableWidget* getTablePic();

    struct Set_report {
        QString description;        //  Описание
        QString prodCode;           //  Шифр изделия
        QString serialNumber;       //  Серийный номер
        quint16 testPressure;       //  Давление испытания, бар
        qint16 testTemperature;    //  Температура испытания, С
        quint16 testWeight;         //  Вес испытания, кг
        QString testOperator;       //  Оператор
        QString testEngineer;       //  Инженер
        QString information;        //  Прочая информация
        QString timeStart;          //  Время начала тестирования
        QString timeDuration;       //  Длительность тестирования
        QString timeEnd;            //  Время окончания тетирования
        QString meters;             //  Измерительные приборы
        quint16 pressure1Start;      //  Давление1 начала тестирования
        quint16 pressure1End;        //  Давление1 окончания тестирования
        quint16 pressure1Max;        //  Максимальное давление1 при тестировании
        quint16 pressure1Min;        //  Минимальное давление1 при тестировании
        quint16 pressure2Start;      //  Давление2 начала тестирования
        quint16 pressure2End;        //  Давление2 окончания тестирования
        quint16 pressure2Max;        //  Максимальное давление2 при тестировании
        quint16 pressure2Min;        //  Минимальное давление2 при тестировании
        quint16 pressure3Start;      //  Давление3 начала тестирования
        quint16 pressure3End;        //  Давление3 окончания тестирования
        quint16 pressure3Max;        //  Максимальное давление3 при тестировании
        quint16 pressure3Min;        //  Минимальное давление3 при тестировании
        qint16 temperStart;        //  Tемпература начала тестирования
        qint16 temperEnd;          //  Tемпература окончания тестирования
        qint16 temperMax;          //  Максимальная температура при тестировании
        qint16 temperMin;          //  Минимальная температура при тестировании
        qint16 tenzoMax;          //  Максимальная нагрузка при тестировании
        qint16 tenzoMin;          //  Минимальная нагрузка при тестировании
        qint16 tenzoStart;      //  Нагрузка начала тестирования
        qint16 tenzoEnd;        //  Нагрузка окончания тестирования

        QString timeTimerStart;            //  Время старта таймера
        QString timeTimerEnd;            //  Время финиша таймера
        QString timeTimerDuration;            //  Длительность таймера

        quint16 pressure1StartTimer;      //  Давление1 старт таймер
        quint16 pressure1EndTimer;        //  Давление1 финиш таймер
        quint16 pressure2StartTimer;      //  Давление2 старт таймер
        quint16 pressure2EndTimer;        //  Давление3 финиш таймер
        quint16 pressure3StartTimer;      //  Давление3 старт таймер
        quint16 pressure3EndTimer;        //  Давление1 финиш таймер
        qint16 pressure1Delta;        //  Изменение давления1 за время таймера
        qint16 pressure2Delta;        //  Изменение давления2 за время таймера
        qint16 pressure3Delta;        //  Изменение давления3 за время таймера
        qint16 temperStartTimer;        //  Tемпература старт таймер
        qint16 temperEndTimer;          //  Tемпература финиш таймер
        qint16 temperDelta;        //  Изменение температуры за время таймера
        QString chart_image_patch;  //  файл скриншота графика

        quint16 selectLinePress;    //  линия давления для отчета
        quint16 selectSensorTemper;    //  датчик температуры для отчета
    };

    Set_report data{};
    void set_prodCode(QString);

   const Set_report get_data();
   ~Dialog_report();

signals:
    void press_ok();


private slots:
    void on_buttonBox_accepted();
    void on_clear_clicked();

    void on_description_textChanged(const QString &arg1);

    void on_prodCode_textChanged(const QString &arg1);

    void on_serialNumber_textChanged(const QString &arg1);

    void on_testPressure_valueChanged(int arg1);

    void on_testTemperature_valueChanged(int arg1);

    void on_testWeight_valueChanged(int arg1);

    void on_meters_currentTextChanged(const QString &arg1);

    void on_information_textChanged();

    void on_testOperator_currentTextChanged(const QString &arg1);

    void on_testEngineer_editTextChanged(const QString &arg1);


    void on_pushButton_addPic_clicked();

    void on_pushButton_dellPic_clicked();


private:
  Ui::Dialog_report *ui;


};

#endif // DIALOG_REPORT_H
