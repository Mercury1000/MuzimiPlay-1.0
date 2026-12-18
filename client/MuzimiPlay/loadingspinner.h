#ifndef LOADINGSPINNER_H
#define LOADINGSPINNER_H

#include <QWidget>
#include <QTimer>

//seek 期间的加载指示。
//mpv 把画面渲染在 screen 的原生子窗口里，普通子控件会被它盖住，
//所以这里做成独立无边框顶层窗口，位置由 PlayerPage 对齐到画面中心
class LoadingSpinner : public QWidget
{
    Q_OBJECT
public:
    explicit LoadingSpinner(QWidget *parent = nullptr);
    void start();
    void stop();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QTimer* timer;
    int angle = 0;
};

#endif // LOADINGSPINNER_H
