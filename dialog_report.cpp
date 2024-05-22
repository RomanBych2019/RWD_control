#include "dialog_report.h"
#include "ui_dialog_report.h"
#include <QDebug>
#include <QFileDialog>

Dialog_report::Dialog_report(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dialog_report)
{
    ui->setupUi(this);
    setWindowTitle("Заполнение протокола испытания");

    QStringList headers{"patch", "description"};
    ui->tableWidget_Pic->setColumnCount(2);
    ui->tableWidget_Pic->setShowGrid(true);
    ui->tableWidget_Pic->setHorizontalHeaderLabels(headers);
    ui->tableWidget_Pic->horizontalHeader()->setStretchLastSection(true);

    connect( this->ui->tableWidget_Pic, SIGNAL(cellChanged(int,int)),
                 this->ui->tableWidget_Pic, SLOT(resizeRowsToContents()) );
        connect( this->ui->tableWidget_Pic->horizontalHeader(), SIGNAL(sectionResized(int,int,int)),
                 this->ui->tableWidget_Pic, SLOT(resizeRowsToContents()) );
}

void Dialog_report::set_prodCode(QString prodCode)
{
    data.prodCode = prodCode;
    ui->prodCode->setText(data.prodCode);
}

Dialog_report::~Dialog_report()
{
    delete ui;
}

QTableWidget* Dialog_report:: getTablePic()
{
    return ui->tableWidget_Pic;
}

void Dialog_report::on_buttonBox_accepted()
{
    data.description = ui->description->text();
    data.prodCode = ui->prodCode->text();
    data.serialNumber = ui->serialNumber->text();
    data.testPressure = ui->testPressure->value();
    data.testTemperature = ui->testTemperature->value();
    data.testWeight = ui->testWeight->value();
    data.meters = ui->meters->currentText();
    data.testOperator = ui->testOperator->currentText();
    data.testEngineer = ui->testEngineer->currentText();
    data.information = ui->information->toPlainText();

    if (ui->radioButton_press1->isChecked())
        data.selectLinePress = 0;
    if (ui->radioButton_press2->isChecked())
        data.selectLinePress = 1;
    if (ui->radioButton_press3->isChecked())
        data.selectLinePress = 2;
    if (ui->radioButton_tenzo->isChecked())
        data.selectLinePress = 3;

    if (ui->radioButton_temper1->isChecked())
        data.selectSensorTemper = 0;
    if (ui->radioButton_temper2->isChecked())
        data.selectSensorTemper = 1;
    if (ui->radioButton_temper_none->isChecked())
        data.selectSensorTemper = 2;
    emit press_ok();
}


void Dialog_report::on_clear_clicked()
{
    ui->description->clear();
    ui->serialNumber->clear();
    ui->testTemperature->setValue(20);
    ui->testPressure->setValue(350);
    ui->testWeight->setValue(1000);
    ui->testOperator->setCurrentIndex(0);
    ui->testEngineer->setCurrentIndex(0);
    ui->information->clear();
    while (ui->tableWidget_Pic->rowCount())
        on_pushButton_dellPic_clicked();
}


void Dialog_report::on_description_textChanged(const QString &arg1)
{
    data.description = arg1;
}

void Dialog_report::on_prodCode_textChanged(const QString &arg1)
{
    data.prodCode = arg1;
}


void Dialog_report::on_serialNumber_textChanged(const QString &arg1)
{
    data.serialNumber = arg1;
}


void Dialog_report::on_testPressure_valueChanged(int arg1)
{
    data.testPressure = arg1;
}


void Dialog_report::on_testTemperature_valueChanged(int arg1)
{
    data.testTemperature = arg1;
}


void Dialog_report::on_testWeight_valueChanged(int arg1)
{
    data.testWeight = arg1;
}


void Dialog_report::on_meters_currentTextChanged(const QString &arg1)
{
    data.meters = arg1;
}


void Dialog_report::on_information_textChanged()
{
    data.information = ui->information->toPlainText();
}


void Dialog_report::on_testOperator_currentTextChanged(const QString &arg1)
{
    data.testOperator = arg1;
}


void Dialog_report::on_testEngineer_editTextChanged(const QString &arg1)
{
    data.testEngineer = arg1;
}



void Dialog_report::on_pushButton_addPic_clicked()
{
    QString file_name = QFileDialog::getOpenFileName(this, "Выбрать картинку", "", " BMP JPG (*.bmp, *.jpg);; All files (*.*);");

    if (file_name.isNull()) {
        return;
    }

    ui->tableWidget_Pic->insertRow(ui->tableWidget_Pic->rowCount());
    ui->tableWidget_Pic->setItem(ui->tableWidget_Pic->rowCount()-1, 0, new QTableWidgetItem(file_name));
    ui->tableWidget_Pic->setItem(ui->tableWidget_Pic->rowCount()-1, 1, new QTableWidgetItem());
}


void Dialog_report::on_pushButton_dellPic_clicked()
{
    ui->tableWidget_Pic->removeRow(ui->tableWidget_Pic->rowCount()-1);
}

