#include "lime_report.h"
#include "ui_lime_report.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlRecord>
#include <LimeReport>
#include <LRCallbackDS>
#include <QDebug>
#include <QStringListModel>
#include <QPrinter>

#ifdef BUILD_WITH_EASY_PROFILER
#include "easy/profiler.h"
#else
# define EASY_BLOCK(...)
# define EASY_END_BLOCK
# define EASY_PROFILER_ENABLE
#endif

Lime_report::Lime_report(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::Lime_report)
{

    ui->setupUi(this);

    setWindowTitle("Создание отчета");

    report = new LimeReport::ReportEngine(this);

    connect(report, SIGNAL(renderStarted()), this, SLOT(renderStarted()));
    connect(report, SIGNAL(renderPageFinished(int)), this, SLOT(renderPageFinished(int)));
    connect(report, SIGNAL(renderFinished()), this, SLOT(renderFinished()));

//    LimeReport::ICallbackDatasource * callbackDatasource = report->dataManager()->createCallbackDatasource("master");
//    connect(callbackDatasource, SIGNAL(getCallbackData(LimeReport::CallbackInfo,QVariant&)),
//            this, SLOT(slotGetCallbackData(LimeReport::CallbackInfo,QVariant&)));
//    connect(callbackDatasource, SIGNAL(changePos(const LimeReport::CallbackInfo::ChangePosType&,bool&)),
//            this, SLOT(slotChangePos(const LimeReport::CallbackInfo::ChangePosType&,bool&)));

//    callbackDatasource = report->dataManager()->createCallbackDatasource("detail");
//    connect(callbackDatasource, SIGNAL(getCallbackData(LimeReport::CallbackInfo,QVariant&)),
//            this, SLOT(slotGetCallbackChildData(LimeReport::CallbackInfo,QVariant&)));
//    connect(callbackDatasource, SIGNAL(changePos(const LimeReport::CallbackInfo::ChangePosType&,bool&)),
//            this, SLOT(slotChangeChildPos(const LimeReport::CallbackInfo::ChangePosType&,bool&)));

//    callbackDatasource = report->dataManager()->createCallbackDatasource("oneSlotDS");
//    connect(callbackDatasource, SIGNAL(getCallbackData(LimeReport::CallbackInfo,QVariant&)),
//            this, SLOT(slotOneSlotDS(LimeReport::CallbackInfo,QVariant&)));

}

Lime_report::~Lime_report()
{
    delete ui;
}

void Lime_report::on_pushButton_clicked()
{
    EASY_PROFILER_ENABLE;
    EASY_BLOCK("design report");
    report->dataManager()->clearUserVariables();
    report->setShowProgressDialog(false);
    report->designReport();
    EASY_END_BLOCK;
#ifdef BUILD_WITH_EASY_PROFILER
    profiler::dumpBlocksToFile("test.prof");
#endif
}

void Lime_report::on_pushButton_2_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this,"Выбор шаблона отчета",QApplication::applicationDirPath()+"/docs/","*.lrxml");
    if (!fileName.isEmpty()) {
        EASY_PROFILER_ENABLE;
        EASY_BLOCK("Load file");
        report->loadFromFile(fileName);
        EASY_END_BLOCK;
        EASY_BLOCK("Set report variable");
        EASY_END_BLOCK;

#ifdef BUILD_WITH_EASY_PROFILER
        profiler::dumpBlocksToFile("test.prof");
#endif

        report->setShowProgressDialog(true);
        report->previewReport();
    }
}


void Lime_report::renderStarted()
{
    if (report->isShowProgressDialog()){
        m_currentPage = 0;
        m_progressDialog = new QProgressDialog(tr("Start render"),tr("Cancel"),0,0,this);
        //m_progressDialog->setWindowModality(Qt::WindowModal);
        connect(m_progressDialog, SIGNAL(canceled()), report, SLOT(cancelRender()));
        QApplication::processEvents();
//        m_progressDialog->show();
    }
}

void Lime_report::renderPageFinished(int renderedPageCount)
{
    if (m_progressDialog){
        m_progressDialog->setLabelText(QString::number(renderedPageCount)+tr(" page rendered"));
        m_progressDialog->setValue(renderedPageCount);
    }
}

void Lime_report::renderFinished()
{
    if (m_progressDialog){
        m_progressDialog->close();
        delete m_progressDialog;
    }
    m_progressDialog = 0;
}

void Lime_report::setData(Dialog_report::Set_report simpleData) const
{
    report->dataManager()->setReportVariable("description", simpleData.description);
    report->dataManager()->setReportVariable("prodCode", simpleData.prodCode);
    report->dataManager()->setReportVariable("serialNumber", simpleData.serialNumber);
    report->dataManager()->setReportVariable("testPressure", simpleData.testPressure);
    report->dataManager()->setReportVariable("testTemperature", simpleData.testTemperature);
    report->dataManager()->setReportVariable("information", simpleData.information);
    report->dataManager()->setReportVariable("timeStart", simpleData.timeStart);
    report->dataManager()->setReportVariable("timeEnd", simpleData.timeEnd);
    report->dataManager()->setReportVariable("meters", simpleData.meters);
    report->dataManager()->setReportVariable("testOperator", simpleData.testOperator);
    report->dataManager()->setReportVariable("testEngineer", simpleData.testEngineer);
    report->dataManager()->setReportVariable("temperStart", simpleData.temperStart);
    report->dataManager()->setReportVariable("temperEnd", simpleData.temperEnd);
    report->dataManager()->setReportVariable("temperMin", simpleData.temperMin);
    report->dataManager()->setReportVariable("temperMax", simpleData.temperMax);
    report->dataManager()->setReportVariable("timeDuration", simpleData.timeDuration);
    report->dataManager()->setReportVariable("chart_image_patch", simpleData.chart_image_patch);

    report->dataManager()->setReportVariable("pressure2Start", simpleData.pressure2Start);
    report->dataManager()->setReportVariable("pressure2End", simpleData.pressure2End);
    report->dataManager()->setReportVariable("pressure2Min", simpleData.pressure2Min);
    report->dataManager()->setReportVariable("pressure2Max", simpleData.pressure2Max);

    report->dataManager()->setReportVariable("pressure3Start", simpleData.pressure3Start);
    report->dataManager()->setReportVariable("pressure3End", simpleData.pressure3End);
    report->dataManager()->setReportVariable("pressure3Min", simpleData.pressure3Min);
    report->dataManager()->setReportVariable("pressure3Max", simpleData.pressure3Max);

    switch (simpleData.selectLinePress) {
    case 0: // выбрана линия Давление 1
        report->dataManager()->setReportVariable("pressureStart", simpleData.pressure1Start);
        report->dataManager()->setReportVariable("pressureEnd", simpleData.pressure1End);
        report->dataManager()->setReportVariable("pressureMin", simpleData.pressure1Min);
        report->dataManager()->setReportVariable("pressureMax", simpleData.pressure1Max);
        break;
    case 1: // выбрана линия Давление 2
        report->dataManager()->setReportVariable("pressureStart", simpleData.pressure2Start);
        report->dataManager()->setReportVariable("pressureEnd", simpleData.pressure2End);
        report->dataManager()->setReportVariable("pressureMin", simpleData.pressure2Min);
        report->dataManager()->setReportVariable("pressureMax", simpleData.pressure2Max);
        break;
     case 2:    // выбрана линия Давление газ
        report->dataManager()->setReportVariable("pressureStart", simpleData.pressure3Start);
        report->dataManager()->setReportVariable("pressureEnd", simpleData.pressure3End);
        report->dataManager()->setReportVariable("pressureMin", simpleData.pressure3Min);
        report->dataManager()->setReportVariable("pressureMax", simpleData.pressure3Max);
        break;
    default:
        break;
    }
}

void Lime_report::setData(QStringList simpleData) const
{
    QStringListModel* stringListModel = new QStringListModel();
    stringListModel->setStringList(simpleData);
    report->dataManager()->addModel("data_table",stringListModel,true);
    foreach (QString str, simpleData) {
        qDebug() << str;
    }
}



