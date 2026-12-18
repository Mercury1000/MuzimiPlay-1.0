#include "volume.h"
#include "ui_volume.h"
#include "util.h"
#include <QMouseEvent>

Volumn::Volumn(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Volume)
{
    ui->setupUi(this);
    //使用 Tool 类型而不是 Popup：弹窗由鼠标悬停控制，
    //不抢占鼠标，音量按钮的点击(静音)可以正常送达
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);//弹出窗口为顶层窗口
    setAttribute(Qt::WA_TranslucentBackground);
    //安装事件过滤器
    ui->volumeBox->installEventFilter(this);

    //按 volume.h 里的默认音量初始化滑块位置
    setVolume(volume);
}

Volumn::~Volumn()
{
    delete ui;
}

void Volumn::setVolume(int v)
{
    //限定范围[0,100]
    if(v < 0) v = 0;
    if(v > 100) v = 100;
    volume = v;

    //音量值 -> 滑块几何：outLine 高 = volume/100*145，y = 150 - 高
    int outH = volume / 100.0 * 145;
    int y = 150 - outH;
    ui->outLine->setGeometry(ui->outLine->x(), y, ui->outLine->width(), outH);

    //更新按钮位置
    int volumeBtnY = ui->outLine->y() - ui->volumeBtn->width()/2;
    //防止显示不全
    if(volumeBtnY > 140) volumeBtnY = 140;
    ui->volumeBtn->move(ui->volumeBtn->x(), volumeBtnY);

    emit volumeChanged(volume);
}

int Volumn::getVolume() const
{
    return volume;
}

bool Volumn::eventFilter(QObject *watched, QEvent *event)
{
    if(watched == ui->volumeBox)
    {
        if(event->type()==QEvent::MouseButtonPress)
        {
            calcVolume();
            emit volumeChanged(volume);
        }
        else if (event->type()==QEvent::MouseButtonRelease)
        {
            emit volumeChanged(volume);
        }
        else if (event->type()==QEvent::MouseMove
                 && (static_cast<QMouseEvent*>(event)->buttons() & Qt::LeftButton))
        {
            calcVolume();
            emit volumeChanged(volume);
        }
        return true;
    }

    return QObject::eventFilter(watched,event);
}

void Volumn::calcVolume()
{
    //把全局坐标转成volumeBox相对坐标
    int y = ui->volumeBox->mapFromGlobal(QCursor().pos()).y();
    //限定范围[5,150]
    y = y<5?5:(y>150?150:y);
    //更新outline
    ui->outLine->setGeometry(ui->outLine->x(),y,ui->outLine->width(),150-y);
    //更新按钮位置
    int volumeBtnY = ui->outLine->y()-ui->volumeBtn->width()/2;
    //防止显示不全
    if(volumeBtnY>140) volumeBtnY=140;

    ui->volumeBtn->move(ui->volumeBtn->x(),volumeBtnY);

    //计算音量大小
    volume = (ui->outLine->height() / (double)145 ) *100;
    LOG()<<"音量大小"<<volume;
}
