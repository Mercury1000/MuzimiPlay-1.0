#include "searchlineedit.h"
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include "util.h"
#include "ripplepushbutton.h"

SearchLineEdit::SearchLineEdit(QWidget *parent)
 : QLineEdit(parent)
{
    setFixedSize(320,36);
    setPlaceholderText("请搜索你感兴趣的视频");
    setTextMargins(33,0,0,0);
    setStyleSheet("SearchLineEdit {"
                  "background-color:#f1f5ec;"
                  "border-radius: 18px;"
                  "font-family : Source Han Sans CN Medium;"
                  "font-size:14px;"
                  "border:none;}"
                  "SearchLineEdit:focus{"
                  "background-color:#d8dcd4;}"
                  "SearchLineEdit:hover{"
                  "background-color:#c9cdc5;}");

    QLabel* searchIcon = new QLabel(this);
    searchIcon->setFixedSize(16,16);
    searchIcon->setPixmap(QPixmap(":/images/homePage/search.png"));
    searchIcon->setStyleSheet("QLabel{background:transparent;}");

    RipplePushButton* searchBtn =new RipplePushButton(this);
    searchBtn->setText("搜索");
    searchBtn->setFixedSize(62,32);
    searchBtn->setStyleSheet("QPushButton{background-color:#bcf0b4;"
                             "border-radius: 16px;"
                             "font-family : 思源黑体 CN Medium;"
                             "font-size:14px;"
                             "color:#235024;}"
                             "QPushButton:hover{"
                             "background-color:#b0e3a9;}"
                             "QPushButton:pressed{"
                             "background-color:#accaa9;}");

    //将图标和按钮添加到布局管理器中
    QHBoxLayout* layout =new QHBoxLayout(this);
    layout->addWidget(searchIcon);
    layout->addStretch();
    layout->addWidget(searchBtn);
    layout->setContentsMargins(11,0,2,0);
    connect(searchBtn,&QPushButton::clicked,this,&SearchLineEdit::onSearchBtnClicked);
    //按下回车
    connect(this,&QLineEdit::returnPressed,this,&SearchLineEdit::onSearchBtnClicked);
}

void SearchLineEdit::onSearchBtnClicked()
{
    LOG() << "搜索按钮被点击";
}
