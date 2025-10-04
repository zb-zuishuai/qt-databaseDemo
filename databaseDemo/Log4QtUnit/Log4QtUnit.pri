SOURCES += \
    $$PWD/helper/log4qthelper.cpp \

HEADERS += \
    $$PWD/helper/log4qthelper.h \

DISTFILES += \
    $$PWD/readme.md

INCLUDEPATH += $$PWD/sdk/Log4Qt/include
DEPENDPATH += $$PWD/sdk/Log4Qt/include
CONFIG(release, debug|release) {
    LIBS += -L$$PWD/sdk/Log4Qt/lib/ -llog4qt

}
else {
    LIBS += -L$$PWD/sdk/Log4Qt/lib/ -llog4qt_d
}


CONFIG(release, debug|release) {
    log4qt.files += $$PWD/sdk/Log4Qt/bin/log4qt.dll
    log4qtConfig.files += $$PWD/sdk/QLog4.properties
}
else {

    log4qt.files += $$PWD/sdk/Log4Qt/bin/log4qt_d.dll
    log4qtConfig.files += $$PWD/sdk/QLog4.properties
}
CONFIG(release, debug|release) {
    log4qt.path += $$OUT_PWD/Release
    log4qtConfig.path += $$OUT_PWD/Release
}
else {
    log4qt.path += $$OUT_PWD/Debug
    log4qtConfig.path += $$OUT_PWD/Debug
}

COPIES += log4qt
COPIES += log4qtConfig
