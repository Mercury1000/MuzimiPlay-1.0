#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QMouseEvent>
#include <QPointer>
#include <QImage>

class PlayerPage;
class QLabel;

QT_BEGIN_NAMESPACE
namespace Ui {
class MuzimiPlayer;
}
QT_END_NAMESPACE

enum StackedWidgetPage
{
    HomePage = 0,
    MyselfPage = 1,
    AdminPage = 2,
    UploadPage = 3, //上传视频页
};

class MuzimiPlayer : public QWidget
{
    Q_OBJECT

public:
    ~MuzimiPlayer() override;
    static MuzimiPlayer* getInstance();
    void showSystemPageBtn(bool isShow);
    void switchToUserInfoPage(const QString& userid);
    //离线进入主界面：在页面区域中央显示网络不通提示
    void showOfflineHint();
    //播放页头像跳转：播放页切非模态、主窗口置顶并复用我的页面加载该用户资料
    void enterUserInfoFromPlayer(PlayerPage* player, const QString& userId);
protected:
    void closeEvent(QCloseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
private:
    explicit MuzimiPlayer(QWidget *parent = nullptr);
    void initUI();
    void initShadowPatch();
    void connectSignalAndSlot();
    void resetSwitchButtonInfo(int pageId);
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void _onSwitchPage(int pageId);
    //backBtn：播放页恢复模态并置顶，退出导航态
    void backToPlayer();

private slots:
    void onSwitchPage(int pageId);
    //导航中的播放页被销毁：退出导航态、隐藏 backBtn
    void onPlayerDestroyed();

private:
    Ui::MuzimiPlayer *ui;
    QPoint dragPos;
    int scrollBarValue;
    QImage shadowPatch;  //窗口投影的九宫格贴图，启动时生成一次
    int shadowPatchScale = 1;
    static MuzimiPlayer* instance;
    //当前处于非模态导航中的播放页；播放页销毁时自动置空
    QPointer<PlayerPage> activePlayerPage;
    QLabel* offlineHint = nullptr;
};
#endif // WIDGET_H
