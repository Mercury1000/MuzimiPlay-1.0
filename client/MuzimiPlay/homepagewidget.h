#ifndef HOMEPAGEWIDGET_H
#define HOMEPAGEWIDGET_H

#include <QWidget>
#include <QPushButton>

namespace Ui {
class HomePageWidget;
}

class HomePageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HomePageWidget(QWidget *parent = nullptr);
    ~HomePageWidget();

private:
    void initKindsAndTags();
    void initRefreshAndTopBtns();
    void initVideos();
    QPushButton* buildSelectBtn(QWidget* parent, const QString &color,const QString &text);
    void resetTags(const QList<QString>& tags);

private slots:
    void onKindBtnClicked(QPushButton* kindBtn);
    void onTagBtnClicked(QPushButton* tagBtn);
    void onRefreshBtnClicked();
    void onTopBtnClicked();
private:
    Ui::HomePageWidget *ui;
    QHash<QString, QList<QString>> tags;
};

#endif // HOMEPAGEWIDGET_H
