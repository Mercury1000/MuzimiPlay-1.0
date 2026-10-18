#include "playslider.h"
#include "ui_playslider.h"

playSlider::playSlider(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::playSlider)
{
    ui->setupUi(this);
}

playSlider::~playSlider()
{
    delete ui;
}

void playSlider::mousePressEvent(QMouseEvent *event)
{
    if(event->button()==Qt::LeftButton)
    {
        playProgress = event->pos().x();
        moveSlider();
        return;
    }
    QWidget::mousePressEvent(event);
}

void playSlider::mouseReleaseEvent(QMouseEvent *event)
{
    if(event->button()==Qt::LeftButton)
    {
        playProgress = event->pos().x();
        moveSlider();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}


void playSlider::mouseMoveEvent(QMouseEvent *event)
{
    //鼠标在进度条窗口内
    if(this->geometry().contains(event->pos()))
    {
        if(event->button()==Qt::LeftButton)
        {
            playProgress = event->pos().x();
            //越界处理
            if(playProgress<0) playProgress=0;

            int maxWidth =this->width();
            if(playProgress>maxWidth) playProgress=maxWidth;

            moveSlider();
            return;
        }
    }
    QWidget::mouseMoveEvent(event);
}

void playSlider::moveSlider()
{
    ui->outLine->setGeometry(ui->outLine->x(),ui->outLine->y(),playProgress,ui->outLine->height());
    ui->sliderHandle->setGeometry(playProgress-ui->sliderHandle->width()/2,ui->sliderHandle->y(),ui->sliderHandle->width(),ui->sliderHandle->height());
}
