#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QMouseEvent>

QT_BEGIN_NAMESPACE
namespace Ui {
class MuzimiPlayer;
}
QT_END_NAMESPACE

enum StackedWidgetPage
{
    HomePage = 0,
    MyPage = 1,
    AdminPage = 2,
    UploadPage = 3, //上传视频页
};

class MuzimiPlayer : public QWidget
{
    Q_OBJECT

public:
    ~MuzimiPlayer() override;
    static MuzimiPlayer* getInstance();
private:
    explicit MuzimiPlayer(QWidget *parent = nullptr);
    void initUI();
    void connectSignalAndSlot();
    void resetSwitchButtonInfo(int pageId);
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private slots:
    void onSwitchPage(int pageId);

private:
    Ui::MuzimiPlayer *ui;
    QPoint dragPos;
    static MuzimiPlayer* instance;
};
#endif // WIDGET_H
