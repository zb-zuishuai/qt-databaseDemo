#include "widget.h"
#include "ui_widget.h"
#include "batterydatabase.h"
#include <QDebug>
Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

}

Widget::~Widget()
{
    delete ui;
}


void Widget::on_pushButton_clicked()
{
    QString batteryCode = "0NPCB006XXXXXAFA4F608282";
    QString newArea1Path = "2.png";

    // 更新区域1图片路径
    BatteryDatabase::getInstance().updateDetectPath(batteryCode, 1, newArea1Path);

    // 查询更新后的电池信息
    BatteryDatabase::getInstance().queryBatteryInfo(batteryCode);
}


void Widget::on_pushButton_2_clicked()
{
    for(int i=0;i<1000;++i)
    {
        QString batteryCode = "0NPCB006XXXXXAFA4F608282_" + QString::number(i);
        QString newArea1Path = "2.png";

        qDebug()<<batteryCode;
        // 更新区域1图片路径
        BatteryDatabase::getInstance().updateDetectPath(batteryCode, 1, newArea1Path);

        // 查询更新后的电池信息
        BatteryDatabase::getInstance().queryBatteryInfo(batteryCode);
    }
}


void Widget::on_pushButton_3_clicked()
{
    // 方法2：分别设置
    QDateTime startTime(QDate(2025, 10, 4), QTime(23, 57, 41));
    QDateTime endTime(QDate(2025, 10, 5), QTime(15, 0, 0));
    QMap<QString, int> stats = BatteryDatabase::getInstance().getStatusCountByTimeRange(startTime, endTime);
    qDebug()<<stats;
}

