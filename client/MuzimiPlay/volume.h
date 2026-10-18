#ifndef VOLUME_H
#define VOLUME_H

#include <QWidget>

namespace Ui {
class Volume;
}

class Volumn : public QWidget
{
    Q_OBJECT

public:
    explicit Volumn(QWidget *parent = nullptr);
    ~Volumn();
    int getVolume() const;
    //按音量值设置滑块位置，范围[0,100]，同时发出 setVolume 信号
    void setVolume(int v);

signals:
    void volumeChanged(int volume);

private:
    bool eventFilter(QObject* watched,QEvent* event) override;
    void calcVolume();
private:
    Ui::Volume *ui;
    //音量成员变量，默认20；静音时置0
    int volume = 20;
};

#endif // VOLUME_H
