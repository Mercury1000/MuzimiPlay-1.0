#ifndef UTIL_H
#define UTIL_H
#include <QString>
#include <QDebug>
#include <QFileInfo>

static QString getFileName(const QString& path)
{
    QFileInfo fileinfo(path);
    return fileinfo.fileName();
}

#define TEST_UI //条件编译UI测试

//封装日志宏
#define TAG QString("[%1:%2]:").arg(getFileName(__FILE__),QString::number(__LINE__))

#define LOG() qDebug().noquote() << TAG


//读取文件操作
static inline QByteArray loadFileToByteArray(const QString& filepath)
{
    QFile file(filepath);
    bool ok = file.open(QFile::ReadOnly);
    if(!ok)
    {
        LOG() << "文件打开失败";
        return QByteArray();
    }
    QByteArray content = file.readAll();
    file.close();
    return content;
}

static inline void writeByteArrayToFile(const QString& fileName,const QByteArray& content)
{
    QFile file(fileName);
    bool ok = file.open(QFile::WriteOnly);
    if(!ok)
    {
        LOG() << "文件打开失败";
    }
    file.write(content); //写入的是文件缓冲区
    file.flush(); // 刷新文件缓冲区到文件
    file.close();
}
#endif // UTIL_H
