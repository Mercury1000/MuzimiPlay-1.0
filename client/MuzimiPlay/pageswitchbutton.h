#ifndef PAGESWITCHBUTTON_H
#define PAGESWITCHBUTTON_H

#include <QPushButton>
#include <QLabel>
#include <QMouseEvent>

class pageSwitchButton : public QPushButton
{
    Q_OBJECT
public:
    pageSwitchButton(QWidget* parent);
    void setIconAndTitle(const QString& iconPath,const QString& title,const int & index);
    void setTextColor(const QString& textColor);
    void setIcon(const QString& iconPath);
    int PageId() const;
private:
    void mousePressEvent(QMouseEvent* event);
signals:
    void switchPage(int pageId);
private:
    QLabel* Btnicon;
    QLabel* Btntitle;
    int pageId;
};

#endif // PAGESWITCHBUTTON_H
