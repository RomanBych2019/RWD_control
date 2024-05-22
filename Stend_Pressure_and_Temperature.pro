QT += core gui
QT += widgets
QT += serialport
QT += serialbus
QT += charts
QT += multimedia
QT += printsupport
QT += xml
QT += qml

requires(qtConfig(combobox))

CONFIG += c++17
#CONFIG -= app_bundle

#TARGET = modbusmaster
#TARGET = terminal
TEMPLATE = app

#greaterThan(QT_MAJOR_VERSION, 4): QT += widgets


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    alarmwindow.cpp \
    chart_new.cpp \
    dialog_report.cpp \
    limreport.cpp \
    main.cpp \
    mainwindow.cpp \
    probe.cpp \
    qcustomplot.cpp \
    settingsdialog.cpp \
    soundplayer.cpp \
    test_data.cpp

HEADERS += \
    alarmwindow.h \
    chart_new.h \
    dialog_report.h \
    limreport.h \
    mainwindow.h \
    probe.h \
    qcustomplot.h \
    settingsdialog.h \
    soundplayer.h \
    test_data.h

FORMS += \
    alarmwindow.ui \
    chart_new.ui \
    dialog_report.ui \
    limreport.ui \
    mainwindow.ui \
    settingsdialog.ui


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    demo_r2.qrc \
    report.qrc \
    resource.qrc



win32:CONFIG(release, debug|release): LIBS += -L$$PWD/Lib/limereport/release/ -llimereport
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/Lib/limereport/debug/ -llimereportd

INCLUDEPATH += $$PWD/Lib/limereport/include
DEPENDPATH += $$PWD/Lib/limereport/include
