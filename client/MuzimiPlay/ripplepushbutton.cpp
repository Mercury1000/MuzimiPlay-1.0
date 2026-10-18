#include "ripplepushbutton.h"
#include <QMouseEvent>
#include <QRegularExpression>

RipplePushButton::RipplePushButton(QWidget *parent)
    : QPushButton(parent)
{
    m_animTimer = new QTimer(this);
    m_animTimer->setInterval(16); // ~60fps
    connect(m_animTimer, &QTimer::timeout, this, &RipplePushButton::onRippleFrame);
}

RipplePushButton::~RipplePushButton()
{

}

void RipplePushButton::mousePressEvent(QMouseEvent *event)
{
    QPushButton::mousePressEvent(event);
    if(!isEnabled())
        return;

    // 创建新涟漪，圆心为鼠标点击位置
    RippleItem item;
    item.center = event->pos();
    item.radius = 0;
    item.opacity = 1.0;
    m_rippleList.append(item);

    m_animTimer->start();
}

void RipplePushButton::onRippleFrame()
{
    bool hasAliveRipple = false;
    for(auto it = m_rippleList.begin(); it != m_rippleList.end(); )
    {
        it->radius += m_rippleSpeed;
        it->opacity -= m_fadeSpeed;

        if(it->opacity <= 0)
        {
            // 透明度归零，移除波纹
            it = m_rippleList.erase(it);
        }
        else
        {
            hasAliveRipple = true;
            ++it;
        }
    }

    if(!hasAliveRipple)
    {
        m_animTimer->stop();
    }
    update();
}

void RipplePushButton::paintEvent(QPaintEvent *event)
{
    QPushButton::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);

    // 裁剪路径：波纹不会跑出按钮圆角，必须和QSS border-radius一致！
    // 从按钮自身样式表读取 border-radius，读不到时默认 20
    QPainterPath clipPath;
    qreal radius = 20;
    QRegularExpression re("border-radius\\s*:\\s*(\\d+)px");
    QRegularExpressionMatch match = re.match(styleSheet());
    if(match.hasMatch())
        radius = match.captured(1).toDouble();
    clipPath.addRoundedRect(rect(), radius, radius);
    painter.setClipPath(clipPath);

    // 绘制所有涟漪
    for(const auto& ripple : m_rippleList)
    {
        QColor color = m_rippleColor;
        color.setAlphaF(color.alphaF() * ripple.opacity);
        painter.setBrush(color);
        painter.drawEllipse(ripple.center, ripple.radius, ripple.radius);
    }
}
