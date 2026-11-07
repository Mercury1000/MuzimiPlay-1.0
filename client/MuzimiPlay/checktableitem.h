#ifndef CHECKTABLEITEM_H
#define CHECKTABLEITEM_H

#include <QWidget>
#include <model/data.h>
#include "playerpage.h"

namespace Ui {
class CheckTableItem;
}

class CheckTableItem : public QWidget
{
    Q_OBJECT

public:
    explicit CheckTableItem(const model::VideoInfo& videoInfo,QWidget *parent = nullptr);
    ~CheckTableItem();
    void initStyleSheet();
private slots:
    void onVideoBtnClicked();
    //操作按钮点击
    void onOperatorBtnClicked();
    //驳回按钮点击
    void onOperatorBtn2Clicked();
private:
    Ui::CheckTableItem *ui;
    model::VideoInfo videoInfo;
    QHash<QString,QString> styleSheet;
    QPointer<PlayerPage> playerPage = nullptr;
};

#endif // CHECKTABLEITEM_H
