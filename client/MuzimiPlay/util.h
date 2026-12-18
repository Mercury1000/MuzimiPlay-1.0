#ifndef UTIL_H
#define UTIL_H

#include <QString>
#include <QDebug>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QThreadPool>
#include <QRunnable>
#include <QPointer>
#include <QCoreApplication>
#include <QDate>
#include <QLocale>
#include <functional>
#include <utility>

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

static inline QImage makeRoundImage(const QByteArray& imageData,int radius)
{
    QImage image;
    image.loadFromData(imageData);
    if(image.isNull())
        return QImage();
    //先按短边居中裁成正方形：圆头像直径固定，直接拉伸会把人脸压扁
    int side = qMin(image.width(),image.height());
    image = image.copy((image.width()-side)/2,(image.height()-side)/2,side,side);
    image = image.scaled(radius*2,radius*2,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    //把图片裁剪成圆形

    //先创建画布(绘图设备)
    QImage output(image.size(),QImage::Format_ARGB32_Premultiplied);
    output.fill(Qt::transparent);
    QPainter painter(&output);
    painter.setRenderHint(QPainter::Antialiasing);

    //创建圆形裁剪路径
    QPainterPath path;
    path.addEllipse(0,0,radius*2,radius*2);
    //设置绘图范围
    painter.setClipPath(path);
    painter.drawImage(0,0,image);

    return output;
}

static inline QIcon makeRoundIcon(const QByteArray& imageData,int radius)
{
    QImage image = makeRoundImage(imageData,radius);
    if(image.isNull())
        return QIcon();
    return QIcon(QPixmap::fromImage(image));
}

//封面按控件尺寸一次画好：等比铺满 + 居中裁回控件尺寸 + 圆角，四角透明才能和页面背景合成
static inline QImage makeRoundedCoverImage(const QImage& source,const QSize& target,int radius)
{
    if(source.isNull() || target.isEmpty())
        return QImage();

    QImage scaled = source.scaled(target,Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
    //KeepAspectRatioByExpanding 是"铺满"，铺满后至少有一边超出 target。
    //不裁回 target 的话，超出那侧的圆角会落在控件之外，看起来就只剩一侧是圆角
    if(scaled.size() != target)
    {
        const int x = (scaled.width() - target.width())/2;
        const int y = (scaled.height() - target.height())/2;
        scaled = scaled.copy(x,y,target.width(),target.height());
    }

    QImage rounded(target,QImage::Format_ARGB32_Premultiplied);
    rounded.fill(Qt::transparent);
    QPainter painter(&rounded);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    path.addRoundedRect(QRectF(rounded.rect()),radius,radius);
    painter.setClipPath(path);
    painter.drawImage(0,0,scaled);
    return rounded;
}

//图片解码放线程池执行，回调在主线程跑；context 先销毁则结果直接丢弃
static inline void runAsyncImageTask(QObject* context,
                                     std::function<QImage()> work,
                                     std::function<void(const QImage&)> done)
{
    QPointer<QObject> ctx(context);
    QThreadPool::globalInstance()->start(QRunnable::create(
        [ctx, work = std::move(work), done = std::move(done)]() mutable
        {
            QImage image = work();
            QMetaObject::invokeMethod(QCoreApplication::instance(),
                [ctx, image, done = std::move(done)]()
                {
                    if(ctx.isNull())
                        return;
                    done(image);
                },Qt::QueuedConnection);
        }));
}

static QString secondToTime(int64_t seconds)
{
    QString time;
    int64_t hours =seconds/60/60,mins=seconds/60%60; //分钟要取模，否则超1小时会显示 01:61:01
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

//上传时间统一显示为 M-dd；入参可以是完整 "yyyy-MM-dd HH:mm:ss"，先截取日期部分
//解析失败时退回原始日期串，避免界面显示空白
static QString formatDate(const QString& dateTimeStr)
{
    QString dateStr = dateTimeStr.left(dateTimeStr.indexOf(' ') >= 0
                                       ? dateTimeStr.indexOf(' ') : dateTimeStr.size());
    QDate date = QDate::fromString(dateStr, "yyyy-MM-dd");
    if(!date.isValid())
    {
        //兼容英文月份名（如 boost to_simple_string 的 2024-May-01），固定英文 locale 解析
        date = QLocale(QLocale::English).toDate(dateStr, "yyyy-MMM-dd");
    }
    return date.isValid() ? date.toString("M-dd") : dateStr;
}

static QString intToString(int64_t n)
{
    if(n < 10000)
        return QString::number(n);
    else
        return QString::asprintf("%0.1lf万",n/10000.0);
}
static QString intToString2(int64_t value)
{
    if(value < 10000){
        return QString::number(value);
    }else{
        return QString::asprintf("%.2lfw", value/10000.0);
    }
}
//禁用态按钮的图标会走 QIcon::Disabled，不显式补图 Qt 会自己生成灰度版
static QIcon keepColorWhenDisabled(QIcon icon, const QSize& size)
{
    icon.addPixmap(icon.pixmap(size, QIcon::Normal, QIcon::Off), QIcon::Disabled, QIcon::Off);
    return icon;
}

//隐藏邮箱中间部分：569334855@qq.com -> 56***4855@qq.com
static QString hideEmail(const QString& email)
{
    int pos = email.indexOf('@');
    if(pos <= 0)
        return email;
    //@前不足7位时无法同时保留前两位和后四位，只保留前两位
    if(pos < 7)
        return email.left(qMin(pos,2)) + QString(qMax(pos - 2,0), '*') + email.mid(pos);
    return email.left(2) + QString(pos - 6, '*') + email.mid(pos - 4);
}
#endif // UTIL_H
