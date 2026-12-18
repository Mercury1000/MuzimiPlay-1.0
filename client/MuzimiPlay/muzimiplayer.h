#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QMouseEvent>
#include <QPointer>
#include <QImage>

class PlayerPage;
class QLabel;
class QGraphicsOpacityEffect;
class QVariantAnimation;
class QSpacerItem;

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
    bool eventFilter(QObject* watched, QEvent* event) override;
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
    //backBtn 统一显隐：播放页导航态 或 首页搜索态 才显示
    void updateBackBtnVisible();
    //搜索聚焦动效：分类渐隐收拢、搜索居中放大；失焦还原
    void expandSearch();
    void collapseSearch();
    //尺寸/位置同帧联动：按两个动画进度实时算居中弹簧宽度
    void syncSearchCenter();

private slots:
    void onSwitchPage(int pageId);
    //导航中的播放页被销毁：退出导航态、隐藏 backBtn
    void onPlayerDestroyed();
    //backBtn 点击分流：播放页导航态回播放页，搜索态回首页
    void onBackBtnClicked();
    //首页进入/离开搜索结果列表
    void onSearchStateChanged(bool inSearch);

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

    //搜索聚焦动效状态
    QWidget* kindTabs = nullptr;
    QWidget* searchEdit = nullptr;
    QGraphicsOpacityEffect* kindsFade = nullptr;
    QVariantAnimation* kindsAnim = nullptr;   //1=分类展开 0=收拢
    QVariantAnimation* searchAnim = nullptr;  //0=常规尺寸 1=居中放大
    QSpacerItem* centerSpacer = nullptr;
    double kindsT = 1.0;
    double searchT = 0.0;
    int kindsBaseWidth = 0;
    int expandFree0 = 0;
    bool searchExpanded = false;
    //首页当前是否处于搜索结果列表
    bool homeInSearch = false;
    //是否处于"从播放页跳到用户资料"的导航态
    bool playerNavActive = false;
};
#endif // WIDGET_H
