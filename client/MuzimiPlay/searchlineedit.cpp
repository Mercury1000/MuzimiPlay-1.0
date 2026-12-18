#include "searchlineedit.h"
#include <QPushButton>
#include <QHBoxLayout>
#include <QIcon>
#include "ripplepushbutton.h"

SearchLineEdit::SearchLineEdit(QWidget *parent)
 : QLineEdit(parent)
{
    setFixedSize(320,36);
    setPlaceholderText("请搜索你感兴趣的视频");
    //左侧不再放图标，文字直接留 16px 胶囊内边距
    setTextMargins(16,0,0,0);
    setStyleSheet("SearchLineEdit {"
                  "background-color:#F1F5EC;"
                  "border-radius: 18px;"
                  "font-family : Source Han Sans CN Medium;"
                  "font-size:14px;"
                  "border:1px solid transparent;}"
                  "SearchLineEdit:hover{"
                  "background-color:#E5EADF;}"
                  "SearchLineEdit:focus{"
                  "background-color:#FFFFFF;"
                  "border:1px solid #4A7549;}");

    RipplePushButton* searchBtn =new RipplePushButton(this);
    //B站式：右侧放大镜图标按钮，不再用文字胶囊
    searchBtn->setFixedSize(28,28);
    searchBtn->setIcon(QIcon(":/images/homePage/search.png"));
    searchBtn->setIconSize(QSize(16,16));
    //点击搜索按钮不抢焦点：避免聚焦动效在点击瞬间误收起
    searchBtn->setFocusPolicy(Qt::NoFocus);
    searchBtn->setStyleSheet("QPushButton{background:transparent;border:none;border-radius:14px;}"
                             "QPushButton:hover{background:#E5EADF;}"
                             "QPushButton:pressed{background:#D3D8CE;}");

    //右侧放大镜按钮 + 弹簧；左侧留白交给 textMargins
    QHBoxLayout* layout =new QHBoxLayout(this);
    layout->addStretch();
    layout->addWidget(searchBtn);
    layout->setContentsMargins(0,0,4,0);
    connect(searchBtn,&QPushButton::clicked,this,&SearchLineEdit::onSearchBtnClicked);
    //按下回车
    connect(this,&QLineEdit::returnPressed,this,&SearchLineEdit::onSearchBtnClicked);
}

void SearchLineEdit::onSearchBtnClicked()
{
    emit searchVideos(text());
}
