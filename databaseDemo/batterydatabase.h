#ifndef BATTERYDATABASE_H
#define BATTERYDATABASE_H

#include <QString>
#include <QSqlDatabase>
#include <QDateTime>
#include <QMutex>

class BatteryDatabase
{
public:
    static BatteryDatabase& getInstance(const QString& dbName = "battery_database.db");

    void updateDetectPath(const QString &batteryCode, int pointIndex, const QString &newPath);//更新

    void updateTrayCode(const QString& batteryCode, const QString& newTrayCode);
    void updateArea1ImagePath(const QString& batteryCode, const QString& newArea1Path);
    void updateArea2ImagePath(const QString& batteryCode, const QString& newArea2Path);
    void updateArea3ImagePath(const QString& batteryCode, const QString& newArea3Path);
    void updateArea4ImagePath(const QString& batteryCode, const QString& newArea4Path);
    void updateDetectionResult(const QString& batteryCode, const QString& newDetectionResult);
    void updateTimestamp(const QString& batteryCode);
    void updateCurrentStatus(const QString& batteryCode, const QString& newStatus);

    void queryBatteryInfo(const QString& batteryCode); //查询字段信息
    QMap<QString, int> getStatusCountByTimeRange(const QDateTime& startTime, const QDateTime& endTime);

private:
    BatteryDatabase(const QString& dbName);
    ~BatteryDatabase();
    BatteryDatabase(const BatteryDatabase&) = delete; // 禁止拷贝构造函数
    //防止这样的代码：BatteryDatabase db2 = db1; 或 BatteryDatabase db2(db1);
    BatteryDatabase& operator=(const BatteryDatabase&) = delete; // 禁止拷贝赋值操作符
    //防止这样的代码：db2 = db1;

private:
    QString databaseName;
    QSqlDatabase db;
    QMutex dbMutex;

    void initDatabase();
    bool openDatabase();
    void createIndexes();//创建索引

    bool ensureRecordExists(const QString& batteryCode);
    void addColumnIfNotExists(const QString& columnName, const QString& columnType);

};

#endif // BATTERYDATABASE_H
