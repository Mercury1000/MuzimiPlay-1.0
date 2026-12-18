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

void playSlider::setPlayStep(double stepRatio)
{
    playProgress = ui->inLine->width()*stepRatio;
    moveSlider();
}

void playSlider::mousePressEvent(QMouseEvent *event)
{
    if(event->button()==Qt::LeftButton)
    {
        playProgress = event->pos().x();
        moveSlider();
        emit sliderPressed();
        emit sliderMoved(posToRatio(playProgress));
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
        emit setPlayProgress(posToRatio(playProgress));
        return;
    }
    QWidget::mouseReleaseEvent(event);
}


void playSlider::mouseMoveEvent(QMouseEvent *event)
{
    if(event->buttons() & Qt::LeftButton)
    {
        playProgress = event->pos().x();
        moveSlider();
        emit sliderMoved(posToRatio(playProgress));
        return;
    }
    QWidget::mouseMoveEvent(event);
}

double playSlider::posToRatio(int x) const
{
    int half = ui->sliderHandle->width()/2;
    int left = ui->inLine->x() + half;
    int right = ui->inLine->x() + ui->inLine->width() - half;
    if(right <= left)
        return 0;
    return qBound(0.0, (double)(x-left)/(right-left), 1.0);
}

void playSlider::resizeEvent(QResizeEvent *event)
{
    //inLine 是绝对坐标、不在布局里，控件变宽时轨道不会自己跟着变，这里手动同步
    int oldTrackW = ui->inLine->width();
    ui->inLine->setGeometry(ui->inLine->x(),ui->inLine->y(),width(),ui->inLine->height());

    //轨道宽度变了，已播放位置按比例换算，否则暂停时拉伸窗口手柄会停在错的位置
    if(oldTrackW > 0 && oldTrackW != width())
        playProgress = (int)(playProgress * (double)width() / oldTrackW);

    moveSlider();
    QWidget::resizeEvent(event);
}

void playSlider::moveSlider()
{
    //两端各留出半径宽度，手柄圆心走到轨道端点即停，避免被父窗口裁掉
    int half = ui->sliderHandle->width()/2;
    int left = ui->inLine->x() + half;
    int right = ui->inLine->x() + ui->inLine->width() - half;
    if(playProgress < left) playProgress = left;
    if(playProgress > right) playProgress = right;

    ui->outLine->setGeometry(ui->outLine->x(),ui->outLine->y(),playProgress,ui->outLine->height());
    ui->sliderHandle->setGeometry(playProgress-half,ui->sliderHandle->y(),ui->sliderHandle->width(),ui->sliderHandle->height());
}
