#include "BatteryDatabase.h"
#include <QSqlQuery>
#include <QDebug>
#include <QSqlError>


BatteryDatabase& BatteryDatabase::getInstance(const QString& dbName)
{
    static BatteryDatabase instance(dbName);
    return instance;
}

BatteryDatabase::BatteryDatabase(const QString& dbName)
    : databaseName(dbName)
{
    // 使用唯一的连接名
    QString connectionName = QString("battery_db_connection_%1").arg(reinterpret_cast<quintptr>(this));
    db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(databaseName);

    initDatabase();
}

BatteryDatabase::~BatteryDatabase()
{
    QMutexLocker locker(&dbMutex);
    if (db.isOpen()) {
        db.close();
    }
    QString connectionName = db.connectionName();
    QSqlDatabase::removeDatabase(connectionName);
}

void BatteryDatabase::initDatabase()
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }

    QSqlQuery query(db);
    query.exec("CREATE TABLE IF NOT EXISTS battery_info ("
               "battery_code TEXT PRIMARY KEY,"
               "tray_code TEXT,"
               "area1_image_path TEXT,"
               "area2_image_path TEXT,"
               "area3_image_path TEXT,"
               "area4_image_path TEXT,"
               "detection_result TEXT,"
               "timestamp DATETIME,"
               "current_status TEXT)");
//    addColumnIfNotExists("area5_image_path", "TEXT");//新增字段

    // 创建其他索引
    createIndexes();

    if (query.lastError().isValid()) {
        qDebug() << "Table creation error: " << query.lastError().text();
    }
}

void BatteryDatabase::createIndexes()
{
    QStringList indexQueries = {
        "CREATE INDEX IF NOT EXISTS idx_timestamp ON battery_info(timestamp)",
        "CREATE INDEX IF NOT EXISTS idx_current_status ON battery_info(current_status)",
        "CREATE INDEX IF NOT EXISTS idx_detection_result ON battery_info(detection_result)",
        "CREATE INDEX IF NOT EXISTS idx_status_timestamp ON battery_info(current_status, timestamp)",
        "CREATE INDEX IF NOT EXISTS idx_tray_code ON battery_info(tray_code)"
    };

    foreach (const QString& sql, indexQueries) {
        QSqlQuery query(db);
        if (!query.exec(sql)) {
            qDebug() << "Create index error:" << query.lastError().text();
        }
    }
}

// 辅助方法：检查并添加字段
void BatteryDatabase::addColumnIfNotExists(const QString& columnName, const QString& columnType)
{
    QSqlQuery checkQuery(db);
    checkQuery.prepare("PRAGMA table_info(battery_info)");

    bool columnExists = false;
    if (checkQuery.exec()) {
        while (checkQuery.next()) {
            if (checkQuery.value(1).toString() == columnName) {
                columnExists = true;
                break;
            }
        }
    }

    if (!columnExists) {
        QSqlQuery addColumnQuery(db);
        addColumnQuery.prepare(QString("ALTER TABLE battery_info ADD COLUMN %1 %2").arg(columnName).arg(columnType));
        if (addColumnQuery.exec()) {
            qDebug() << "Added new column:" << columnName;
        } else {
            qDebug() << "Failed to add column" << columnName << ":" << addColumnQuery.lastError().text();
        }
    }
}

bool BatteryDatabase::openDatabase()
{
    if (!db.isOpen()) {
        if (!db.open()) {
            qDebug() << "Database could not be opened: " << db.lastError().text();
            return false;
        }
    }
    return true;
}


bool BatteryDatabase::ensureRecordExists(const QString& batteryCode)
{
    QSqlQuery insertQuery(db);
    insertQuery.prepare("INSERT OR IGNORE INTO battery_info (battery_code, timestamp) VALUES (:battery_code, :timestamp)");
    insertQuery.bindValue(":battery_code", batteryCode);
    insertQuery.bindValue(":timestamp", QDateTime::currentDateTime());

    if (!insertQuery.exec()) {
        qDebug() << "Ensure record exists error:" << insertQuery.lastError().text();
        return false;
    }

    // 如果插入成功，changes() > 0；如果记录已存在，changes() == 0
    return true;
}

// 方案1A：使用数字索引
void BatteryDatabase::updateDetectPath(const QString& batteryCode, int pointIndex, const QString& newPath)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }

    // 确保记录存在
    if (!ensureRecordExists(batteryCode)) {
        return;
    }

    // 根据索引确定字段名
    QString fieldName;
    switch (pointIndex) {
    case 1: fieldName = "area1_image_path"; break;
    case 2: fieldName = "area2_image_path"; break;
    case 3: fieldName = "area3_image_path"; break;
    case 4: fieldName = "area4_image_path"; break;
    default:
        qDebug() << "Invalid point index:" << pointIndex;
        return;
    }

    // 执行更新
    QSqlQuery query(db);
    query.prepare(QString("UPDATE battery_info SET %1 = :new_path, timestamp = :timestamp WHERE battery_code = :battery_code").arg(fieldName));
    query.bindValue(":new_path", newPath);
    query.bindValue(":battery_code", batteryCode);
    query.bindValue(":timestamp", QDateTime::currentDateTime());


    if (!query.exec()) {
        qDebug() << QString("Update area%1 image path error: ").arg(pointIndex) << query.lastError().text();
    } else {
        qDebug() << QString("Area%1 image path updated for battery: %2").arg(pointIndex).arg(batteryCode);
    }
}


void BatteryDatabase::updateTrayCode(const QString& batteryCode, const QString& newTrayCode)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }

    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET tray_code = :new_tray_code WHERE battery_code = :battery_code");
    query.bindValue(":new_tray_code", newTrayCode);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update tray code error: " << query.lastError().text();
    }
}


void BatteryDatabase::updateArea1ImagePath(const QString& batteryCode, const QString& newArea1Path)
{

    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }

    // 先检查记录是否存在，如果不存在则插入
    QSqlQuery checkQuery(db);
    checkQuery.prepare("SELECT COUNT(*) FROM battery_info WHERE battery_code = :battery_code");
    checkQuery.bindValue(":battery_code", batteryCode);

    if (checkQuery.exec() && checkQuery.next()) {
        if (checkQuery.value(0).toInt() == 0) {
            // 记录不存在，先插入基础记录
            QSqlQuery insertQuery(db);
            insertQuery.prepare("INSERT INTO battery_info (battery_code, timestamp) VALUES (:battery_code, :timestamp)");
            insertQuery.bindValue(":battery_code", batteryCode);
            insertQuery.bindValue(":timestamp", QDateTime::currentDateTime());
            insertQuery.exec();
        }
    }

    // 然后更新特定字段
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET area1_image_path = :new_area1_path WHERE battery_code = :battery_code");
    query.bindValue(":new_area1_path", newArea1Path);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec()) {
        qDebug() << "Update area1 image path error: " << query.lastError().text();
    } else {
        qDebug() << "Area1 image path updated for battery:" << batteryCode;
    }
}


void BatteryDatabase::updateArea2ImagePath(const QString& batteryCode, const QString& newArea2Path)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET area2_image_path = :new_area2_path WHERE battery_code = :battery_code");
    query.bindValue(":new_area2_path", newArea2Path);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update area2 image path error: " << query.lastError().text();
    }
}

void BatteryDatabase::updateArea3ImagePath(const QString& batteryCode, const QString& newArea3Path)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET area3_image_path = :new_area3_path WHERE battery_code = :battery_code");
    query.bindValue(":new_area3_path", newArea3Path);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update area3 image path error: " << query.lastError().text();
    }
}

void BatteryDatabase::updateArea4ImagePath(const QString& batteryCode, const QString& newArea4Path)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET area4_image_path = :new_area4_path WHERE battery_code = :battery_code");
    query.bindValue(":new_area4_path", newArea4Path);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update area4 image path error: " << query.lastError().text();
    }
}

void BatteryDatabase::updateDetectionResult(const QString& batteryCode, const QString& newDetectionResult)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET detection_result = :new_detection_result WHERE battery_code = :battery_code");
    query.bindValue(":new_detection_result", newDetectionResult);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update detection result error: " << query.lastError().text();
    }
}

void BatteryDatabase::updateTimestamp(const QString& batteryCode)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET timestamp = :new_timestamp WHERE battery_code = :battery_code");
    query.bindValue(":new_timestamp", QDateTime::currentDateTime());
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update timestamp error: " << query.lastError().text();
    }
}

void BatteryDatabase::updateCurrentStatus(const QString& batteryCode, const QString& newStatus)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }
    QSqlQuery query(db);
    query.prepare("UPDATE battery_info SET current_status = :new_status WHERE battery_code = :battery_code");
    query.bindValue(":new_status", newStatus);
    query.bindValue(":battery_code", batteryCode);

    if (!query.exec())
    {
        qDebug() << "Update current status error: " << query.lastError().text();
    }
}

void BatteryDatabase::queryBatteryInfo(const QString& batteryCode)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return;
    }

    QSqlQuery query(db);
    query.prepare("SELECT tray_code, area1_image_path, area2_image_path, "
                  "area3_image_path, area4_image_path, detection_result, "
                  "timestamp, current_status "
                  "FROM battery_info WHERE battery_code = :battery_code");
    query.bindValue(":battery_code", batteryCode);

    if (query.exec() && query.next()) {
        // 使用字段名或明确的索引
        QString trayCode = query.value("tray_code").toString();
        QString area1Path = query.value("area1_image_path").toString();
        QString area2Path = query.value("area2_image_path").toString();
        QString area3Path = query.value("area3_image_path").toString();
        QString area4Path = query.value("area4_image_path").toString();
        QString detectionResult = query.value("detection_result").toString();
        QDateTime timestamp = query.value("timestamp").toDateTime();
        QString currentStatus = query.value("current_status").toString();

        qDebug() << "Battery Code: " << batteryCode
                 << "Tray Code: " << trayCode
                 << "Area 1 Image Path: " << area1Path
                 << "Area 2 Image Path: " << area2Path
                 << "Area 3 Image Path: " << area3Path
                 << "Area 4 Image Path: " << area4Path
                 << "Detection Result: " << detectionResult
                 << "Timestamp: " << timestamp.toString("yyyy-MM-dd hh:mm:ss")
                 << "Current Status: " << currentStatus;
    } else {
        qDebug() << "No record found for battery code:" << batteryCode;
    }
}

QMap<QString, int> BatteryDatabase::getStatusCountByTimeRange(const QDateTime& startTime, const QDateTime& endTime)
{
    QMutexLocker locker(&dbMutex);
    if (!openDatabase()) {
        return QMap<QString, int>();
    }

    QSqlQuery query(db);
    query.prepare("SELECT current_status, COUNT(*) as count "
                  "FROM battery_info "
                  "WHERE timestamp BETWEEN :start_time AND :end_time "
                  "GROUP BY current_status");
    query.bindValue(":start_time", startTime);
    query.bindValue(":end_time", endTime);

    QMap<QString, int> results;
    if (query.exec()) {
        while (query.next()) {
            QString status = query.value("current_status").toString();
            int count = query.value("count").toInt();
            results[status] = count;
        }
    }
    return results;
}
