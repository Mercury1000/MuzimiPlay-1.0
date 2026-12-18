#ifndef PAGINATOR_H
#define PAGINATOR_H

#include <QWidget>
#include <QLineEdit>
#include "pagebutton.h"

class Paginator : public QWidget
{
    Q_OBJECT
public:
    explicit Paginator(int pageCount,QWidget *parent = nullptr);
    void setCurrentPageSilently(int pageNum);
private:
    void setBtnStyle(QPushButton* btn);
    void initSignalAndSlots();
    void jumpToPage(int pageNum);
    void jumpToPageCase1(int pageNum);
    void jumpToPageCase2(int pageNum);
    void jumpToPageCase3(int pageNum);

private slots:
    void prevPage();
    void nextPage();
    void pageBtnClicked();

signals:
    void pageSwitched(int pageNum);
private:
    int pageCount = 7;  //分页器包含总页数
    int pageSize = 20;  //一页显示数据条数
    int currentPage =1; //当前页号

    //上一页、下一页
    QPushButton* prevPageBtn;
    QPushButton* nextPageBtn;
    //页面切换按钮
    QList<PageButton*> pageBtns;
    //跳转指定页编辑框
    QLineEdit* pageEdit;
};

#endif // PAGINATOR_H
