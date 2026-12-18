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
    void setVolume(int v);
    int getVolume() const;
signals:
    void volumeChanged(int volume);

private:
    bool eventFilter(QObject* watched,QEvent* event) override;
    void calcVolume();
private:
    Ui::Volume *ui;
    int volume = 40;
};

#endif // VOLUME_H
