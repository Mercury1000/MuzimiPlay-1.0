#ifndef HOMEPAGEWIDGET_H
#define HOMEPAGEWIDGET_H

#include <QWidget>
#include <QPushButton>

namespace Ui {
class HomePageWidget;
}

// 向服务器获取视频列表的方式
enum class VideoListStyle
{
    AllStyle,
    KindStyle,
    TagStyle,
    SearchStyle
};

class HomePageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HomePageWidget(QWidget *parent = nullptr);
    ~HomePageWidget();
    //主窗口切回首页时也会调用刷新，需公开
    void onRefreshBtnClicked();
    //退出搜索态：清空搜索框并回到首页全部视频
    void exitSearch();

signals:
    //进入/离开搜索结果列表时发出，供主窗口决定左上角返回按钮的显隐
    void searchStateChanged(bool inSearch);

private:
    void initKindsAndTags();
    void initRefreshAndTopBtns();
    void initVideos();
    void connectSignalAndSlot();
    QPushButton* buildSelectBtn(QWidget* parent, const QString &color,const QString &text);
    void resetTags(const QList<QString>& tags);
    void clearLayoutVideos();
    void requestVideoList();
    //统一改列表来源并同步搜索态（搜索态决定左上角返回按钮显隐）
    void setVideoListStyle(VideoListStyle style);

private slots:
    void onHomeBtnClicked();
    void onKindBtnClicked(QPushButton* kindBtn);
    void onTagBtnClicked(QPushButton* tagBtn);
    void onTopBtnClicked();
    void updateVideoList();
    void onSearchVideos(const QString& searchText);
    void onScrollBarValueChanged(int value);
private:
    Ui::HomePageWidget *ui;
    QString curKind; //保存当前选择的分类
    QString curTag; //保存当前选择的标签
    QPushButton* homeBtn = nullptr; //分类栏最前面的首页按钮

    //标记最近一次获取视频列表的方式
    VideoListStyle videoListStyle;
    bool loading = false;
};

#endif // HOMEPAGEWIDGET_H
