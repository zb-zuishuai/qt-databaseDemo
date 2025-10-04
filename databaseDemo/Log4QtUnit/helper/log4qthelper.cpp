#include "log4qthelper.h"
using namespace Log4Qt;

Log4QtHelper* Log4QtHelper::m_Instance = nullptr;

Log4QtHelper::Log4QtHelper(QObject* parent) : QObject(parent)
{
    if(confFilePath.isEmpty())
    {
        confFilePath = QApplication::applicationDirPath() + "/QLog4.properties";
    }
    this->Init();
}

Log4QtHelper::~Log4QtHelper()
{
}

Log4QtHelper* Log4QtHelper::Instance()
{
    if(m_Instance == nullptr)
    {
        m_Instance = new Log4QtHelper();
    }
    return m_Instance;
}
void Log4QtHelper::Init()
{
    //判断文件是否存在
    QFileInfo configFile(this->confFilePath);
    if(!this->confFilePath.isEmpty() && configFile.exists())
    {
        PropertyConfigurator::configure(this->confFilePath);
        //实例化节点对象
        if(logInfo == NULL)
        {
            logInfo = Log4Qt::Logger::logger("info");
        }
        if(logWarn == NULL)
        {
            logWarn = Log4Qt::Logger::logger("warn");
        }
        if(logDebug == NULL)
        {
            logDebug = Log4Qt::Logger::logger("debug");
        }
        if(logError == NULL)
        {
            logError = Log4Qt::Logger::logger("error");
        }
    }
}
/**
 * @brief QLogHelper::GetLogInfo
 * @return
 */
Logger* Log4QtHelper::GetLogInfo()
{
    return this->logInfo;
}
/**
 * @brief QLogHelper::GetLogWarn
 * @return
 */
Logger* Log4QtHelper::GetLogWarn()
{
    return this->logWarn;
}
/**
 * @brief QLogHelper::GetLogDebug
 * @return
 */
Logger* Log4QtHelper::GetLogDebug()
{
    return this->logDebug;
}
/**
 * @brief QLogHelper::GetLogError
 * @return
 */
Logger* Log4QtHelper::GetLogError()
{
    return this->logError;
}
/**
 * @brief QLogHelper::LogInfo
 * @param txt
 */
void Log4QtHelper::LogInfo(QString txt)
{
    this->logInfo->info(txt);
}
/**
 * @brief QLogHelper::LogWarn
 * @param txt
 */
void Log4QtHelper::LogWarn(QString txt)
{
    this->logWarn->warn(txt);
}
/**
 * @brief QLogHelper::LogDebug
 * @param txt
 */
void Log4QtHelper::LogDebug(QString txt)
{
    this->logDebug->debug(txt);
}
/**
 * @brief QLogHelper::LogError
 * @param txt
 */
void Log4QtHelper::LogError(QString txt)
{
    this->logError->error(txt);
}
