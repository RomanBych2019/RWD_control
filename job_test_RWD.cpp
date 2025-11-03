#include "QDebug"

#include "job_test_RWD.h"
#include "ui_job_test_RWD.h"

#include <QFileDialog>


Job_test::Job_test(QString name, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::job_test)
{
    ui->setupUi(this);

    QFont font;
    font.setPointSize(8);
    ui->tableWidget_job->horizontalHeader()->setFont(font);
    ui->tableWidget_job->setFont(font);
    if (name == "rwd")
    {
        QStringList headers{"Скорость, %", "Позиция, %", "t, мин"};
        ui->tableWidget_job->setColumnCount(3);
        ui->tableWidget_job->setShowGrid(true);
        ui->tableWidget_job->setHorizontalHeaderLabels(headers);
        ui->tableWidget_job->setColumnWidth(0, 90);
        ui->tableWidget_job->setColumnWidth(1, 80);
        ui->tableWidget_job->setColumnWidth(2, 80);
        ui->tableWidget_job->horizontalHeader()->setStretchLastSection(true);
    }
}


int Job_test::getPeriod()
{
    return _probe_counter_period;
}

int Job_test::getTimeWork(int t, bool flag)
{
    if (settings.size() == 0)
        return 0;

    int time = 0;
    for ( uint i = 0; i < _probe_counter_period; i++)
        time+= settings.at(i).at(ui->tableWidget_job->columnCount());
    if (flag)
        time += settings.back().at(ui->tableWidget_job->columnCount());

    return 100 * (1.0 * time - t/60000.0 ) / _all_time_work;
}

bool Job_test::setPeriod()
{
    if (_probe_counter_period < settings.size() - 1)
    {
        _probe_counter_period++;
        return false;
    }
    return true;
}

std::vector<std::vector<int>> Job_test::getSettings()
{
    return settings;
}


void Job_test::on_pushButton_Addrow_job_clicked()
{
    ui->tableWidget_job->insertRow(ui->tableWidget_job->rowCount());
    ui->tableWidget_job->setRowHeight(ui->tableWidget_job->rowCount()-1, 14);

    ui->tableWidget_job->setItem(ui->tableWidget_job->rowCount()-1, 0, new QTableWidgetItem("1"));
    ui->tableWidget_job->setItem(ui->tableWidget_job->rowCount()-1, 1, new QTableWidgetItem("0"));
    if (ui->tableWidget_job->columnCount() == 3)
        ui->tableWidget_job->setItem(ui->tableWidget_job->rowCount()-1, 2, new QTableWidgetItem("0"));

    for (auto i = 0; i < ui->tableWidget_job->columnCount(); i++) {
        ui->tableWidget_job->item(ui->tableWidget_job->rowCount()-1, i)->setTextAlignment(Qt::AlignCenter);
    }
}


void Job_test::on_pushButton_Remowrow_job_clicked()
{
    ui->tableWidget_job->removeRow(ui->tableWidget_job->rowCount()-1);
    ui->lineEdit_job_name->setText("");
}

std::vector<std::vector<int>> Job_test::table_to_vect(QTableWidget *tab)
{
    std::vector<std::vector<int>> res{};
    for (auto i = 0;  i < tab->rowCount(); i++) {
        std::vector<int> tmp{};
        for (auto j = 0; j < tab->columnCount(); j++) {
            if (!ui->tableWidget_job->item(i,j)->text().isEmpty())
                tmp.push_back(ui->tableWidget_job->item(i,j)->text().toInt());
            else
                tmp.push_back(0);
        }
        res.push_back(tmp);
    }
    return res;
}

void Job_test::on_pushButton_job_save_clicked()
{
    settings = table_to_vect(ui->tableWidget_job);

    if (settings.empty())
        return;

    QString fileName = QFileDialog::getSaveFileName(this, tr("Сохранить шаблон"), ui->lineEdit_job_name->text(),"PSV(*.psv);;All Files (*.*)");
    std::ofstream output(fileName.toLocal8Bit().constData());

    QString out{};
    for (const auto &row : settings) {
        if (ui->tableWidget_job->columnCount() == 3)
            out += QString::number(row.at(0)) + "\t" + QString::number(row.at(1)) + "\t" + QString::number(row.at(2)) + "\n";
        else
            out += QString::number(row.at(0)) + "\t" + QString::number(row.at(1)) + "\n";
    }

    output << out.toStdString();

    QString n = fileName;
    auto pos = n.lastIndexOf("/");
    if (pos != -1) {
        QString tmp{};
        tmp = n.remove(0, pos + 1);
        tmp = tmp.left(tmp.length() - 4);
        ui->lineEdit_job_name->setText(tmp);
    }
}

void Job_test::on_pushButton_job_load_clicked()
{
    QString file_name;
    QString tmp_str;
    std::vector<int> vec_t{};
    char c = {};

    file_name = QFileDialog::getOpenFileName(this, "Выбрать шаблон", "", "PSV (*.psv);; All files (*.*);");

    if (file_name.isNull()) {
        ui->lineEdit_job_name->setText(tr("Шаблон не выбран"));
        return;
    }

    while (ui->tableWidget_job->rowCount()) {
        on_pushButton_Remowrow_job_clicked();
    }

    QString n = file_name;
    std::vector<std::vector<int>> job_setting{};

    std::fstream input(file_name.toLocal8Bit().constData());

    while (input.get(c)) {
        if ((c == '\t' || c == ';')) {
            vec_t.push_back(tmp_str.toInt());
            tmp_str = "";
        } else if (c == '\n') {
            vec_t.push_back(tmp_str.toInt());
            job_setting.push_back(vec_t);
            vec_t.clear();
            tmp_str = "";
        } else {
            tmp_str += c;
        }
    }

    for (uint i = 0; i < job_setting.size(); i++) {
        ui->tableWidget_job->insertRow(ui->tableWidget_job->rowCount());
        for (uint j = 0; j < job_setting.at(i).size(); j++) {
            ui->tableWidget_job->setItem(i, j, new QTableWidgetItem(QString::number(job_setting.at(i).at(j))));
            ui->tableWidget_job->item(i, j)->setTextAlignment(Qt::AlignCenter);
        }
    }

    auto pos = n.lastIndexOf("/");
    if (pos != -1) {
        QString tmp{};
        tmp = n.remove(0, pos + 1);
        tmp = tmp.left(tmp.length() - 4);
        ui->lineEdit_job_name->setText(tmp);
    }
}


void Job_test::on_pushButton_Start_job_clicked()
{
    settings = table_to_vect(ui->tableWidget_job);
    if (settings.empty())
    {
        ui->pushButton_Start_job->setChecked(false);
        return;
    }

    //        for (int i = 0; i < ui->tableWidget_job->rowCount(); i++) {
    //            if (ui->tableWidget_job->item(i,0)->text().toInt() < 1 || ui->tableWidget_job->item(i,0)->text().toInt() > 2) {
    ////                statusBar()->showMessage(tr("Неверный ввод номера датчика давления"), 10000);
    //                ui->pushButton_Start_job->setChecked(false);
    //                return;
    //            }
    //        }

    if (timer_job != nullptr)
    {
        return;
    }

    {
        ui->pushButton_job_load->setEnabled(false);
        ui->pushButton_job_save->setEnabled(false);
        ui->pushButton_Addrow_job->setEnabled(false);
        ui->pushButton_Remowrow_job->setEnabled(false);
    }

    timer_job = new QTimer();
    connect(timer_job, SIGNAL(timeout()), this, SLOT(slotTimerJob()));

    emit RWD_Start(settings.begin()->at(0), settings.begin()->at(1));
    settings = job_start(settings, timer_job);

    ui->pushButton_Start_job->setChecked(true);
    ui->pushButton_Pause_job->setEnabled(true);
    ui->pushButton_Start_job->setEnabled(false);
    ui->pushButton_Start_job->setStyleSheet("background-color: Red; color: White");
    ui->pushButton_Stop_job->setEnabled(true);
}


void Job_test::slotTimerJob()
{
    timer_job->stop();

    if (settings.size() == 0)
    {
        delete timer_job;
        timer_job = nullptr;
        on_pushButton_Stop_job_clicked();
    }
    else
    {
        emit RWD_Start(settings.begin()->at(0), settings.begin()->at(1));
        settings = job_start(settings, timer_job);
    }
}


std::vector<std::vector<int>> Job_test::job_start(std::vector<std::vector<int>> &settings, QTimer *timer)
{
    if (settings.size() == 0)
        return {};

    timer->start(settings.begin()->back() * 1000 * 60);

    if (settings.size() == 1)
    {
        this->update_progressbar_job();
        return {};
    }
    else
    {
        std::vector<std::vector<int>> set{settings.size() - 1};
        auto begin = settings.begin();
        begin++;

        std::copy(begin, settings.end(), set.begin());
        this->update_progressbar_job();
        return set;
    }
}


void Job_test::update_progressbar_job()
{
    auto set = table_to_vect(ui->tableWidget_job);
    int all_time = 0;
    if (set.size())
        for (auto row : set)
            all_time += row.at(2);
    int t = 0;
    if (settings.size())
        for (auto row : settings)
            t += row.at(2);

    qDebug() << all_time << t << 100.0 * (all_time - t)/all_time;
    ui->progressBar_job->setValue(100.0 * (all_time - t)/all_time);
}


void Job_test::on_pushButton_Stop_job_clicked()
{
    emit Srop_job_RWD();
    delete timer_job;
    timer_job = nullptr;
    settings.clear();
    ui->pushButton_Start_job->setEnabled(true);
    ui->pushButton_Start_job->setChecked(false);
    ui->pushButton_Start_job->setStyleSheet("");
    ui->pushButton_Pause_job->setEnabled(false);

    ui->pushButton_job_load->setEnabled(true);
    ui->pushButton_job_save->setEnabled(true);
    ui->pushButton_Addrow_job->setEnabled(true);
    ui->pushButton_Remowrow_job->setEnabled(true);
}


void Job_test::on_pushButton_Pause_job_clicked()
{
    if (timer_job != nullptr)
    {
        if (timer_job->isActive())
        {
            remaining_timer_test_job = timer_job->remainingTime();
            timer_job->stop();
            timer_job->setInterval(remaining_timer_test_job);
            ui->pushButton_Pause_job->setChecked(true);
        }
        else
        {
            timer_job->start();
            ui->pushButton_Pause_job->setChecked(false);
        }
    }
}

