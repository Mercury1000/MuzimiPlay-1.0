#ifndef UTIL_H
#define UTIL_H

#include <QString>
#include <QDebug>
#include <QFileInfo>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>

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

static inline QIcon makeRoundIcon(const QByteArray& imageData,int radius)
{
    QPixmap pixmap;
    pixmap.loadFromData(imageData);
    if(pixmap.isNull())
        return QIcon();
    //忽略缩放过程宽高比
    pixmap =pixmap.scaled(radius*2,radius*2,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
    //把图片裁剪成圆形

    //先创建画布(绘图设备)
    QPixmap output = QPixmap(pixmap.size());
    output.fill(Qt::transparent);
    QPainter painter(&output);
    painter.setRenderHint(QPainter::Antialiasing);

    //创建圆形裁剪路径
    QPainterPath path;
    path.addEllipse(0,0,radius*2,radius*2);
    //设置绘图范围
    painter.setClipPath(path);
    painter.drawPixmap(0,0,pixmap);

    return QIcon(output);
}

static QString secondToTime(int64_t seconds)
{
    QString time;
    int64_t hours =seconds/60/60,mins=seconds/60;
    seconds %=60;
    //小时存在才显示
    if(hours)
    {
        time+= QString::asprintf("%02lld:",hours);
    }
    //拼接分和秒
    time+= QString::asprintf("%02lld:%02lld",mins,seconds);
    return time;
}

static QString intToString(int64_t n)
{
    if(n < 10000)
        return QString::number(n);
    else
        return QString::asprintf("%0.1lf万",n/10000.0);
}

#endif // UTIL_H
