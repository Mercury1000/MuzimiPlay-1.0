#ifndef PAGESWITCHBUTTON_H
#define PAGESWITCHBUTTON_H

#include <QPushButton>
#include <QLabel>
#include <QMouseEvent>

class QGraphicsOpacityEffect;
class QVariantAnimation;

//Kazumi 式侧栏按钮：平时只有图标紧挨排列；选中/悬浮时胶囊只包裹图标，
//选中态动态长高腾出空间，文字在胶囊下方淡入弹出
class pageSwitchButton : public QPushButton
{
    Q_OBJECT
public:
    pageSwitchButton(QWidget* parent);
    void setIconAndTitle(const QString& iconPath,const QString& title,const int & index);
    void setTextColor(const QString& textColor);
    void setIcon(const QString& iconPath);
    int PageId() const;
private:
    void mousePressEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    //禁用基类"点击自动反选"：选中态只由外部 setChecked 管理，
    //否则 release 会把程序化设上的选中态反选掉（选中一闪即逝的根因）
    void nextCheckState() override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    //胶囊配色单一来源：选中/悬浮/按下四态，代码驱动无伪态残态
    void updateCapsule();
signals:
    void switchPage(int pageId);
private:
    QWidget* iconCapsule = nullptr;   //只包裹图标的胶囊层
    QLabel* Btnicon;
    QLabel* Btntitle;
    QGraphicsOpacityEffect* titleFade = nullptr;
    QGraphicsOpacityEffect* iconFade = nullptr;
    QVariantAnimation* expandAnim = nullptr;
    double expandT = 0.0;             //0=收起(仅图标) 1=展开(图标+文字)
    int pageId;
};

#endif // PAGESWITCHBUTTON_H