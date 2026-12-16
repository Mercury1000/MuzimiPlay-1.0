#include "startuppage.h"
#include <QLabel>
#include <QFrame>
#include <QVBoxLayout>
#include "model/datacenter.h"

StartupPage::StartupPage(QDialog *parent)
    : QDialog(parent)
{
    // Qt::FramelessWindowHint：去掉窗口的边框，即没有标题栏
    // Qt::Tool：将窗口设置为工具窗口，图标不在标题栏显示
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(1450,860);

    // 子底框铺满整个窗口，由它绘制 12px 圆角白底
    QFrame* bg = new QFrame(this);
    bg->setObjectName("startupBg");
    bg->setStyleSheet("#startupBg{"
                      "background-color : #FFFFFF;"
                      "border : none;"
                      "border-radius : 12px;"
                      "}");
    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0,0,0,0);
    outerLayout->setSpacing(0);
    outerLayout->addWidget(bg);

    QLabel* imageLabel = new QLabel(bg);
    imageLabel->setPixmap(QPixmap(":/images/startupPage/MuzimiPlay.png"));
    imageLabel->move(185, 127);

    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::loginTempUserDone,this,[=]
    {
        loginSuccess =true;
        dataCenter->buildTempUserInfo();
        loadUserInfoSuccess = true;
    });
    connect(dataCenter,&model::DataCenter::loginWithSessionIdDone,this,[=](bool ok,const QString&,bool isGuest,int errorCode)
    {
        if(ok){
            loginSuccess =true;
            if(isGuest){
                dataCenter->buildTempUserInfo();
                loadUserInfoSuccess = true;
            }else{
                dataCenter->getMyselfInfoAsync();
            }
        }else if(errorCode == network::SESSION_INVALID){
            //会话无效：清掉本地保存的sessionId，改用临时用户登录
            dataCenter->setLoginSessionId("");
            dataCenter->saveDataFile();
            dataCenter->loginTempUserAsync();
        }else{
            //网络不通或服务端其它错误：保留sessionId，直接进入主界面
            offline = true;
            loginSuccess = true;
            loadUserInfoSuccess = true;
        }
    });
    connect(dataCenter,&model::DataCenter::getMyselfInfoDone,this,[=]{
        loadUserInfoSuccess = true;
    });
}

void StartupPage::startTimer()
{
    QTimer* timer = new QTimer(this);
    auto dataCenter = model::DataCenter::getInstance();
    connect(timer,&QTimer::timeout,this,[=]()
            {
                if(loginSuccess && loadUserInfoSuccess)
                {
                    timer->stop();
                    this->close();
                }
            });
    timer->start(2000);

    //如果sessionId为空，说明用户第一次使用MuzimiPlay，使用临时用户登录
    if(dataCenter->getLoginSessionId().isEmpty()||dataCenter->getMyselfInfo()->isTempUser())
        dataCenter->loginTempUserAsync();
    else
        dataCenter->loginWithSessionIdAsync();

}
