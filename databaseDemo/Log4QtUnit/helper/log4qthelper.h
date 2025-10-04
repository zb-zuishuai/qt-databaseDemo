#ifndef LOG4QTHELPER_H
#define LOG4QTHELPER_H

#include <QObject>
#include <QFileInfo>
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <log4qt/logger.h>
#include <log4qt/basicconfigurator.h>
#include <log4qt/propertyconfigurator.h>
class Log4QtHelper : public QObject
{
    Q_OBJECT
public:
    static Log4QtHelper* Instance();
    void Init();
    Log4Qt::Logger* GetLogInfo();
    Log4Qt::Logger* GetLogWarn();
    Log4Qt::Logger* GetLogDebug();
    Log4Qt::Logger* GetLogError();
    void LogInfo(QString);
    void LogWarn(QString);
    void LogDebug(QString);
    void LogError(QString);
signals:
private:
    explicit Log4QtHelper(QObject* parent = nullptr);
    ~Log4QtHelper();
public slots:

private:
    Log4Qt::Logger* logInfo = nullptr;
    Log4Qt::Logger* logWarn = nullptr;
    Log4Qt::Logger* logDebug = nullptr;
    Log4Qt::Logger* logError = nullptr;
    QString confFilePath = nullptr;

    static Log4QtHelper* m_Instance;
};
#endif // LOG4QTHELPER_H
