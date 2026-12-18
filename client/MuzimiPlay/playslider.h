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
    void setPlayStep(double stepRatio);

private:
    //重写基类中的鼠标按下、释放、移动事件
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    //进度条适应窗口最大化尺寸
    void resizeEvent(QResizeEvent* event) override;
    void moveSlider();
    //按手柄圆心可走的区间换算
    double posToRatio(int x) const;
signals:
    //松手提交 seek
    void setPlayProgress(double playRatio);
    //开始拖动
    void sliderPressed();
    //拖动中预览
    void sliderMoved(double playRatio);
private:
    Ui::playSlider *ui;
    int playProgress=0;
};

#endif // PLAYSLIDER_H
