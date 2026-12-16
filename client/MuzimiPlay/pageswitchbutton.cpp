#include "pageswitchbutton.h"

pageSwitchButton::pageSwitchButton(QWidget *parent) :QPushButton(parent)
{
    setFixedSize(48,46);
    Btnicon = new QLabel(this);
    Btnicon->setGeometry((48-24)/2,0,24,24);
    Btntitle = new QLabel(this);
    Btntitle->setGeometry(0,30,48,16);

    this->setStyleSheet("border:none;");
}

void pageSwitchButton::setIconAndTitle(const QString &iconPath, const QString &title, const int &index)
{
    setIcon(iconPath);
    Btntitle->setText(title);
    Btntitle->setAlignment(Qt::AlignCenter);
    pageId =index;
}

void pageSwitchButton::setTextColor(const QString &textColor)
{
    Btntitle->setStyleSheet("font-family :MiSans VF;"
                            "font-size : 12px;"
                            "font-weight : bold;"
                            "color:"+textColor+";");
}

void pageSwitchButton::setIcon(const QString &iconPath)
{
    Btnicon->setPixmap(QPixmap(iconPath));
}

int pageSwitchButton::PageId() const
{
    return pageId;
}

void pageSwitchButton::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton)
    {
        setTextColor("#3b4b38");
        emit switchPage(pageId);
    }
    QPushButton::mousePressEvent(event);
}

