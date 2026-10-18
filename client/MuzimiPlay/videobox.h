#ifndef VIDEOBOX_H
#define VIDEOBOX_H

#include <QWidget>
#include "playerpage.h"

namespace Ui {
class VideoBox;
}

class VideoBox : public QWidget
{
    Q_OBJECT

public:
    explicit VideoBox(QWidget *parent = nullptr);
    ~VideoBox();
protected:
    bool eventFilter(QObject* watched,QEvent* event);
    void onPlayClicked();
private:
    Ui::VideoBox *ui;
    PlayerPage* playerPage;
};

#endif // VIDEOBOX_H
