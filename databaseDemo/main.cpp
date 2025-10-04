#include "widget.h"

#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QDebug>
#include <QSqlError>
#include "Log4QtUnit/helper/log4qthelper.h"
#include "batterydatabase.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    Log4QtHelper::Instance();//日志
    BatteryDatabase::getInstance();

    Widget w;
    w.show();
    return a.exec();
}
