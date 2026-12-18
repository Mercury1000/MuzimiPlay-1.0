#ifndef ROLETABLE_H
#define ROLETABLE_H

#include <QWidget>
#include "paginator.h"

namespace Ui {
class RoleTable;
}

class RoleTable : public QWidget
{
    Q_OBJECT

public:
    explicit RoleTable(QWidget *parent = nullptr);
    ~RoleTable();
private:
    void initStyle();
    //获取管理员列表
    void getAdminList(int page);
    //重置分页器
    void resetPaginator(int pageCount);
private slots:
    //更新管理员列表信息到界面
    void updateAdminListUI();
    void onInsertBtnClicked();
    void onResetBtnClicked();
    void onQueryBtnClicked();
private:
    Ui::RoleTable *ui;
    //key:选中/未选中 value:对应样式
    QMap<QString,QString> styleSheet;
    Paginator* paginator = nullptr;
    int page = 1;
};

#endif // ROLETABLE_H
