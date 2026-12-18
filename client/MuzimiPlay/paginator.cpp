#include "paginator.h"
#include <QHBoxLayout>
#include <QLabel>

Paginator::Paginator(int pageCount,QWidget *parent)
    : QWidget(parent)
{
    this->pageCount = pageCount;
    //宽度随内容自适应，避免最小宽度过大在窄窗口横向溢出
    this->setMinimumHeight(32);

    QHBoxLayout* layout = new QHBoxLayout(this);
    this->setLayout(layout);
    layout->setContentsMargins(0,0,4,0);
    layout->setSpacing(8);

    prevPageBtn = new QPushButton(this);
    prevPageBtn->setIcon(QIcon(":/images/admin/arrow-left.png"));
    setBtnStyle(prevPageBtn);

    nextPageBtn = new QPushButton(this);
    nextPageBtn->setIcon(QIcon(":/images/admin/arrow-right.png"));
    setBtnStyle(nextPageBtn);

    //创建页面切换按钮
    if(pageCount<=7)
    {
        for(int i=1;i<=pageCount;++i)
        {
            PageButton* pageBtn = new PageButton(i);

            if(i==1)
                pageBtn->setActive(true);

            pageBtns.append(pageBtn);
        }
    }
    else
    {
        //如果超过7个页面，前5个按钮文本显示页号，第6个设为折叠，第7个显示总页数
        for(int i=1;i<=5;i++)
        {
            PageButton* pageBtn = new PageButton(i);
            if(i==1)
                pageBtn->setActive(true);

            pageBtns.append(pageBtn);
        }
        PageButton* foldedBtn = new PageButton(0);
        foldedBtn->setFolded(true);
        pageBtns.append(foldedBtn);

        PageButton* lastBtn = new PageButton(pageCount);
        pageBtns.append(lastBtn);
    }

    //创建跳转输入框
    pageEdit = new QLineEdit(this);
    pageEdit->setFixedSize(QSize(48, 32));
    pageEdit->setAlignment(Qt::AlignLeft);
    pageEdit->setStyleSheet("QLineEdit{"
                            "background-color: #FFFFFF; "
                            "border: 1px solid #DDDDDD; "
                            "border-radius: 6px; "
                            "padding-left: 12px; }"
                            "QLineEdit:focus{"
                            "border: 1px solid #4A7549; }");

    //创建"跳转至"和"页"的QLabel
    QLabel* jumpToLabel = new QLabel("跳转至");
    QLabel* pageLabel = new QLabel("页");

    initSignalAndSlots();

    //将元素添加至布局器
    layout->addStretch();
    layout->addWidget(prevPageBtn);
    for(int i=0;i<pageBtns.size();i++)
    {
        layout->addWidget(pageBtns[i]);
    }
    layout->addWidget(nextPageBtn);
    layout->addWidget(jumpToLabel);
    layout->addWidget(pageEdit);
    layout->addWidget(pageLabel);
}

void Paginator::setBtnStyle(QPushButton *btn)
{
    btn->setIconSize(QSize(12, 12));
    btn->setFixedSize(QSize(32, 32));
    btn->setStyleSheet("QPushButton {"
                       "color: #424940; "
                       "background-color: transparent; "
                       "border: none; "
                       "border-radius: 16px;}"
                       "QPushButton:hover {"
                       "background-color: #E5EADF;}"
                       "QPushButton:pressed {"
                       "background-color: #D3D8CE;}");
}

void Paginator::initSignalAndSlots()
{
    connect(prevPageBtn,&QPushButton::clicked,this,&Paginator::prevPage);
    connect(nextPageBtn,&QPushButton::clicked,this,&Paginator::nextPage);
    for(int i=0;i<pageBtns.size();i++)
    {
        connect(pageBtns[i],&QPushButton::clicked,this,&Paginator::pageBtnClicked);
    }
    connect(pageEdit,&QLineEdit::returnPressed,this,[=](){
        int pageNum = pageEdit->text().toInt();
        if(pageNum<1) {
            pageNum=1;pageEdit->setText(QString::number(1));
        }
        if(pageNum>pageCount) {
            pageNum=pageCount;pageEdit->setText(QString::number(pageCount));
        }
        jumpToPage(pageNum);
    });
}

void Paginator::jumpToPage(int pageNum)
{
    //判断页数合法性
    if(pageNum<1||pageNum>pageCount) return;

    setCurrentPageSilently(pageNum);
    emit pageSwitched(pageNum);
}

void Paginator::setCurrentPageSilently(int pageNum)
{
    if(pageNum<1||pageNum>pageCount) return;

    currentPage =pageNum;
    if(pageCount<=7){
        //总页数不超过7，直接将指定按钮设置为激活状态，不需要折叠按钮
        for(auto& pageBtn:pageBtns)
        {
            pageBtn->setActive(false);
        }
        pageBtns[pageNum-1]->setActive(true);
    }
    else
    {
        if(pageNum<=5)
        {
            //情况1：显示前5页，有一个折叠按钮6
            jumpToPageCase1(pageNum);
        }
        else if(pageNum>=pageCount-4)
        {
            //情况2：显示后5页，有一个折叠按钮2
            jumpToPageCase2(pageNum);
        }
        else
        {
            //情况3：显示中间三页,有两个折叠按钮2、6
            jumpToPageCase3(pageNum);
        }
    }
}

void Paginator::jumpToPageCase1(int pageNum)
{
    //page<=5
    for(int i=0;i<pageBtns.size();i++)
    {
        if(i==6) pageBtns[i]->setPage(pageCount);
        else pageBtns[i]->setPage(i+1);

        if(pageBtns[i]->getPage()==pageNum) pageBtns[i]->setActive(true);
        else pageBtns[i]->setActive(false);

        if(i==5) pageBtns[i]->setFolded(true);
        else pageBtns[i]->setFolded(false);
    }
}

void Paginator::jumpToPageCase2(int pageNum)
{
    //page>=pageCount-4
    for(int i=0;i<pageBtns.size();i++)
    {
        if(i==0) pageBtns[i]->setPage(1);
        else pageBtns[i]->setPage(pageCount+i-6);

        if(pageBtns[i]->getPage()==pageNum) pageBtns[i]->setActive(true);
        else pageBtns[i]->setActive(false);

        if(i==1) pageBtns[i]->setFolded(true);
        else pageBtns[i]->setFolded(false);
    }

}

void Paginator::jumpToPageCase3(int pageNum)
{
    //page>5&&page<pageCount-4
    pageBtns[0]->setPage(1);
    pageBtns[1]->setPage(pageNum-2);
    pageBtns[2]->setPage(pageNum-1);
    pageBtns[3]->setPage(pageNum);
    pageBtns[4]->setPage(pageNum+1);
    pageBtns[5]->setPage(pageNum+2);
    pageBtns[6]->setPage(pageCount);

    for(int i=0;i<pageBtns.size();i++)
    {
        if(i==3) pageBtns[i]->setActive(true);
        else pageBtns[i]->setActive(false);

        if(i==1 || i==5) pageBtns[i]->setFolded(true);
        else pageBtns[i]->setFolded(false);
    }
}

void Paginator::prevPage()
{
    if(currentPage==1)
        return;
    jumpToPage(currentPage-1);
}

void Paginator::nextPage()
{
    if(currentPage==pageCount)
        return;
    jumpToPage(currentPage+1);
}

void Paginator::pageBtnClicked()
{
    //获取触发该信号的按钮 : sender()可以获取该信号的发送者
    int pageNum =static_cast<PageButton*>(sender())->getPage();
    jumpToPage(pageNum);
}
