#ifndef UIMOTION_H
#define UIMOTION_H

// ============================================================
// UiMotion：纯展示层动效助手（无任何业务逻辑/信号槽连接改动）
// - applyCardShadow：卡片淡绿投影 + 悬浮 150ms 微抬 + 按下 90ms 轻回弹
// - fadeIn：页面切换 220ms OutCubic 淡入（结束后移除特效，零常驻开销）
// 阴影基色 rgba(25,44,25,α) 由主色墨绿 #192C19 派生，色相不变
// ============================================================

#include <QWidget>
#include <QEvent>
#include <QCursor>
#include <QPointer>
#include <QPropertyAnimation>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QEasingCurve>

namespace UiMotion {

// 卡片悬浮微抬：只动画阴影参数，不动几何，不干扰布局
class CardShadowFilter : public QObject
{
public:
    CardShadowFilter(QWidget *target, QGraphicsDropShadowEffect *effect)
        : QObject(target), m_target(target), m_effect(effect) {}

protected:
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        if (obj != m_target || !m_effect)
            return false;
        switch (event->type()) {
        case QEvent::Enter:
            animate(24.0, 7.0, 48, 150);   // 悬浮：影更深更抬
            break;
        case QEvent::Leave:
            // 移入子控件时父控件也会收到 Leave，仍在卡片内则忽略
            if (m_target && m_target->rect().contains(m_target->mapFromGlobal(QCursor::pos())))
                break;
            animate(16.0, 3.0, 30, 150);
            break;
        case QEvent::MouseButtonPress:
            animate(10.0, 1.0, 24, 90);    // 按下：影收缩，轻微下压感
            break;
        case QEvent::MouseButtonRelease:
            animate(24.0, 7.0, 48, 150);   // 释放：回弹到悬浮态
            break;
        default:
            break;
        }
        return false;   // 只观察，不拦截任何事件
    }

private:
    void animate(qreal blur, qreal offsetY, int alpha, int duration)
    {
        if (!m_effect)
            return;
        auto *a1 = new QPropertyAnimation(m_effect, "blurRadius", m_effect);
        a1->setDuration(duration);
        a1->setEndValue(blur);
        a1->setEasingCurve(QEasingCurve::OutCubic);
        a1->start(QAbstractAnimation::DeleteWhenStopped);

        auto *a2 = new QPropertyAnimation(m_effect, "offset", m_effect);
        a2->setDuration(duration);
        a2->setEndValue(QPointF(0, offsetY));
        a2->setEasingCurve(QEasingCurve::OutCubic);
        a2->start(QAbstractAnimation::DeleteWhenStopped);

        m_effect->setColor(QColor(25, 44, 25, alpha));
    }

    QPointer<QWidget> m_target;
    QPointer<QGraphicsDropShadowEffect> m_effect;
};

// 给卡片接入淡绿投影 + 悬浮微抬（重复调用安全：先查已有特效）
inline void applyCardShadow(QWidget *card)
{
    if (!card || qobject_cast<QGraphicsDropShadowEffect *>(card->graphicsEffect()))
        return;
    auto *effect = new QGraphicsDropShadowEffect(card);
    effect->setBlurRadius(16.0);
    effect->setOffset(0, 3);
    effect->setColor(QColor(25, 44, 25, 30));
    card->setGraphicsEffect(effect);
    card->installEventFilter(new CardShadowFilter(card, effect));
}

// 页面淡入：220ms OutCubic，结束后移除特效避免常驻渲染开销
inline void fadeIn(QWidget *page, int duration = 220)
{
    if (!page)
        return;
    auto *effect = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effect);    // 替换旧特效时旧动画随父对象一并销毁
    auto *anim = new QPropertyAnimation(effect, "opacity", effect);
    anim->setDuration(duration);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    QPointer<QWidget> guard(page);
    QObject::connect(anim, &QPropertyAnimation::finished, page, [guard, effect]() {
        if (guard && guard->graphicsEffect() == effect)
            guard->setGraphicsEffect(nullptr);
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

} // namespace UiMotion

#endif // UIMOTION_H