#ifndef CHECKTABLE_H
#define CHECKTABLE_H

#include <QWidget>
#include <QShowEvent>
#include "paginator.h"
namespace Ui {
class CheckTable;
}

class CheckTable : public QWidget
{
    Q_OBJECT

public:
    explicit CheckTable(QWidget *parent = nullptr);
    ~CheckTable();
private:
    void getVideoList(int page);
    void resetPaginator(int pageCount);
    void showEvent(QShowEvent* event);

private slots:
    void onResetBtnClicked();
    void onQueryBtnClicked();
    void updateCheckTable(const QString& userId,const QString& whichPage);
private:
    Ui::CheckTable *ui;
    Paginator* paginator;
    int page = 1;
};

#endif // CHECKTABLE_H
