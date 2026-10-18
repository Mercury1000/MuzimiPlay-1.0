#ifndef PLAYSLIDER_H
#define PLAYSLIDER_H

#include <QWidget>
#include <QMouseEvent>
namespace Ui {
class playSlider;
}

class playSlider : public QWidget
{
    Q_OBJECT

public:
    explicit playSlider(QWidget *parent = nullptr);
    ~playSlider();

private:
    //重写基类中的鼠标按下、释放、移动事件
    void mousePressEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void moveSlider();

private:
    Ui::playSlider *ui;
    int playProgress=0;
};

#endif // PLAYSLIDER_H
