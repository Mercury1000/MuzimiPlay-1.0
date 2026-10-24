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
    void showDelBtn();
private:
    Ui::VideoBox *ui;
    PlayerPage* playerPage = nullptr;     // 懒创建，必须初始化，否则 if(playerPage==nullptr) 读到脏值
};

#endif // VIDEOBOX_H
