#ifndef LIME_REPORT_H
#define LIME_REPORT_H

#include <QProgressDialog>
#include <QDialog>
#include <QMainWindow>
#include <QStringListModel>
#include "lrreportengine.h"
#include "dialog_report.h"


namespace Ui {
class Lime_report;
}

class Lime_report: public QMainWindow
{
public:
    Q_OBJECT

public:
    explicit Lime_report(QWidget *parent = 0);
    void setData (Dialog_report::Set_report simpleData) const;
    void setData(QStringList simpleData) const;
    ~Lime_report();

public slots:
     void on_pushButton_2_clicked();
     void on_pushButton_clicked();

private slots:
//    void on_pushButton_clicked();
//    void on_pushButton_2_clicked();
    void renderStarted();
    void renderPageFinished(int renderedPageCount);
    void renderFinished();
//    void slotGetCallbackData(LimeReport::CallbackInfo info, QVariant& data);
//    void slotChangePos(const LimeReport::CallbackInfo::ChangePosType& type, bool& result);
//    void slotGetCallbackChildData(LimeReport::CallbackInfo info, QVariant& data);
//    void slotChangeChildPos(const LimeReport::CallbackInfo::ChangePosType& type, bool& result);
//    void slotOneSlotDS(LimeReport::CallbackInfo info, QVariant& data);
private:
//    void prepareData(QSqlQuery* ds, LimeReport::CallbackInfo info, QVariant &data);


private:
    Ui::Lime_report *ui;
    LimeReport::ReportEngine *report;
    QProgressDialog* m_progressDialog;
    int m_currentPage;
    int m_currentMasterRecord;
    QVector<QString> m_childData;

    int m_currentCustomerRecord;
    int m_currentOrderRecord;
};

#endif // LIME_REPORT_H
