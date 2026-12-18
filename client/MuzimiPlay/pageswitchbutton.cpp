#include "pageswitchbutton.h"
#include <QGraphicsOpacityEffect>
#include <QVariantAnimation>
#include <QEvent>

pageSwitchButton::pageSwitchButton(QWidget *parent) :QPushButton(parent)
{
    //收起态仅图标胶囊高度；展开态长高 20px 腾给文字
    setFixedSize(56,36);

    //基础规则：去掉 Fusion 默认按钮框/焦点框，按钮本体永远透明
    setStyleSheet("pageSwitchButton{background:transparent;border:none;outline:none;}");

    //胶囊层只包裹图标，文字落在胶囊外下方；配色由代码按状态驱动，确定无残态
    iconCapsule = new QWidget(this);
    iconCapsule->setObjectName("iconCapsule");
    iconCapsule->setAttribute(Qt::WA_StyledBackground,true);
    iconCapsule->setGeometry(0,0,56,32);

    Btnicon = new QLabel(iconCapsule);
    Btnicon->setGeometry((56-24)/2,4,24,24);
    iconFade = new QGraphicsOpacityEffect(Btnicon);
    iconFade->setOpacity(0.72);
    Btnicon->setGraphicsEffect(iconFade);
    Btntitle = new QLabel(this);
    Btntitle->setGeometry(0,36,56,16);
    Btntitle->setAlignment(Qt::AlignCenter);
    titleFade = new QGraphicsOpacityEffect(Btntitle);
    titleFade->setOpacity(0.0);
    Btntitle->setGraphicsEffect(titleFade);
    Btntitle->hide();

    //选中态切换：高度与文字透明度联动动画；文字选中后常驻，切换才收起
    expandAnim = new QVariantAnimation(this);
    expandAnim->setDuration(160);
    expandAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(expandAnim,&QVariantAnimation::valueChanged,this,[this](const QVariant& v){
        expandT = v.toDouble();
        setFixedHeight(qRound(36+20*expandT));
        titleFade->setOpacity(expandT);
        if(expandT <= 0.0)
            Btntitle->hide();
        else
            Btntitle->show();
    });
    connect(this,&QPushButton::toggled,this,[this](bool on){
        updateCapsule();
        expandAnim->stop();
        expandAnim->setStartValue(expandT);
        expandAnim->setEndValue(on ? 1.0 : 0.0);
        expandAnim->start();
    });
    updateCapsule();
}

void pageSwitchButton::updateCapsule()
{
    //胶囊只属于选中态（照参考图）；未选中悬浮不出胶囊，反馈落在图标提亮上
    const QString color = isChecked() ? (underMouse() ? "#B0E3A9" : "#BCF0B4") : "transparent";
    iconCapsule->setStyleSheet(QString("#iconCapsule{background:%1;border-radius:16px;}").arg(color));
    iconFade->setOpacity((isChecked() || underMouse()) ? 1.0 : 0.72);
}

void pageSwitchButton::enterEvent(QEnterEvent *event)
{
    QPushButton::enterEvent(event);
    updateCapsule();
}

void pageSwitchButton::leaveEvent(QEvent *event)
{
    QPushButton::leaveEvent(event);
    updateCapsule();
}

void pageSwitchButton::setIconAndTitle(const QString &iconPath, const QString &title, const int &index)
{
    setIcon(iconPath);
    Btntitle->setText(title);
    Btntitle->setAlignment(Qt::AlignCenter);
    pageId =index;
}

void pageSwitchButton::setTextColor(const QString &textColor)
{
    Btntitle->setStyleSheet("font-family :MiSans VF;"
                            "font-size : 12px;"
                            "font-weight : bold;"
                            "color:"+textColor+";");
}

void pageSwitchButton::setIcon(const QString &iconPath)
{
    Btnicon->setPixmap(QPixmap(iconPath));
}

int pageSwitchButton::PageId() const
{
    return pageId;
}

void pageSwitchButton::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton)
    {
        emit switchPage(pageId);
    }
    QPushButton::mousePressEvent(event);
    updateCapsule();
}

void pageSwitchButton::mouseReleaseEvent(QMouseEvent *event)
{
    QPushButton::mouseReleaseEvent(event);
    updateCapsule();
}

void pageSwitchButton::nextCheckState()
{
    //空实现：点击不改变勾选态，选中/取消统一走 resetSwitchButtonInfo 的 setChecked
}