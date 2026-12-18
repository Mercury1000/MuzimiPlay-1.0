#ifndef CHECKTABLE_H
#define CHECKTABLE_H

#include <QWidget>
#include <QShowEvent>
#include "paginator.h"
#include "model/data.h"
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
    void restoreLastSuccessfulPage();
    void showEvent(QShowEvent* event);

private slots:
    void onResetBtnClicked();
    void onQueryBtnClicked();
    void updateCheckTable(const QString& userId,const QString& whichPage);
private:
    Ui::CheckTable *ui;
    Paginator* paginator;
    int page = 1;
    int lastSuccessfulPage = 1;
    //点击查询按钮时的视频状态，分页器翻页时沿用它
    model::VideoStatus videoStatus = model::noStatus;
};

#endif // CHECKTABLE_H
