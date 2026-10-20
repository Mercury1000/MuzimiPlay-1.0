#include "pagebutton.h"

PageButton::PageButton(int pageNum,QWidget *parent)
    : QPushButton(parent)
{
    this->pageNum =pageNum;
    //设置按钮尺寸以及图标尺寸
    setFixedSize(32,32);
    setIconSize(QSize(16,16));
    //设置按钮文本
    if(isFoldedBtn)
    {
        setText("...");
    }else {
        setText(QString::number(pageNum));
    }
    setStyleSheet("QPushButton {"
                  "color: #000000; "
                  "background-color: #FFFFFF; "
                  "border: 1px solid #D9D9D9; "
                  "border-radius: 2px;}");
}

void PageButton::setActive(bool active)
{
    this->isActiveBtn=active;
    if(active)
    {
        setStyleSheet("QPushButton {"
                      "color: #235024; "
                      "background-color: #bcf0b4; "
                      "border: 1px solid #bcf0b4; "
                      "border-radius: 2px;}");
    }else
    {
        setStyleSheet("QPushButton {"
                      "color: #000000; "
                      "background-color: #FFFFFF; "
                      "border: 1px solid #D9D9D9; "
                      "border-radius: 2px;}");
    }
}

void PageButton::setFolded(bool folded)
{
    this->isFoldedBtn =folded;
    if(isFoldedBtn)
    {
        setText("...");
    }else {
        setText(QString::number(pageNum));
    }
}

void PageButton::setPage(int pageNum)
{
    this->pageNum=pageNum;
    setText(QString::number(pageNum));
}

bool PageButton::getActive() const
{
    return isActiveBtn;
}

bool PageButton::getFolded() const
{
    return isFoldedBtn;
}

int PageButton::getPage() const
{
    return pageNum;
}
