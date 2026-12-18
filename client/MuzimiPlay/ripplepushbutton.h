#ifndef RIPPLEPUSHBUTTON_H
#define RIPPLEPUSHBUTTON_H

#include <QPushButton>
#include <QPainter>
#include <QTimer>
#include <QList>
#include <QPainterPath>

struct RippleItem
{
    QPointF center;
    qreal radius;
    qreal opacity;
};

class RipplePushButton : public QPushButton
{
    Q_OBJECT
public:
    explicit RipplePushButton(QWidget *parent = nullptr);
    ~RipplePushButton() override;

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onRippleFrame();

private:
    QList<RippleItem> m_rippleList;
    QTimer* m_animTimer;

    // 波纹参数，可自行调整
    const qreal m_rippleSpeed = 4.5;
    const qreal m_fadeSpeed = 0.05;
    const QColor m_rippleColor = QColor(25,44,25,80);
};

#endif // RIPPLEPUSHBUTTON_H
