#ifndef ROLETABLEITEM_H
#define ROLETABLEITEM_H

#include <QWidget>
#include <QMap>
#include <model/data.h>

namespace Ui {
class RoleTableItem;
}

class RoleTableItem : public QWidget
{
    Q_OBJECT

public:
    explicit RoleTableItem(QWidget *parent,const model::AdminInfo& adminInfo,int seqNum);
    ~RoleTableItem();
private:
    void initStyleSheet();
    void updateUI(int seqNum);

private slots:
    void onEditBtnClicked();
    void onStatusBtnClicked();
    void onDelBtnClicked();

private:
    Ui::RoleTableItem *ui;
    //key:按钮文本 value:对应样式
    QMap<QString,QString> styleSheet;
    //单个管理员信息
    model::AdminInfo adminInfo;
    model::UserStatus previousUserStatus = model::noUserStatus;
    bool statusChangePending = false;
};

#endif // ROLETABLEITEM_H
