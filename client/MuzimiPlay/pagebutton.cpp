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
                  "color: #424940; "
                  "font-size: 14px; "
                  "background-color: transparent; "
                  "border: none; "
                  "border-radius: 16px;}"
                  "QPushButton:hover {"
                  "background-color: #E5EADF;}"
                  "QPushButton:pressed {"
                  "background-color: #D3D8CE;}");
}

void PageButton::setActive(bool active)
{
    this->isActiveBtn=active;
    if(active)
    {
        setStyleSheet("QPushButton {"
                      "color: #FFFFFF; "
                      "font-size: 14px; "
                      "background-color: #4A7549; "
                      "border: none; "
                      "border-radius: 16px;}"
                      "QPushButton:hover {"
                      "background-color: #538452;}"
                      "QPushButton:pressed {"
                      "background-color: #3F643F;}");
    }else
    {
        setStyleSheet("QPushButton {"
                      "color: #424940; "
                      "font-size: 14px; "
                      "background-color: transparent; "
                      "border: none; "
                      "border-radius: 16px;}"
                      "QPushButton:hover {"
                      "background-color: #E5EADF;}"
                      "QPushButton:pressed {"
                      "background-color: #D3D8CE;}");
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
