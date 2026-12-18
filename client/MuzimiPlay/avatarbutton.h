#ifndef AVATARBUTTON_H
#define AVATARBUTTON_H
#include <QPushButton>
#include <QLabel>
#include <QMouseEvent>

class MyPushButton : public QPushButton
{
    Q_OBJECT
public:
    explicit MyPushButton(QWidget* parent = nullptr);
    void setClickedStatus(bool enable);
protected:
    void mousePressEvent(QMouseEvent* event) override;
private:
    bool clickedStatus = true;
};

class AvatarButton : public MyPushButton
{
    Q_OBJECT
public:
    explicit AvatarButton(QWidget *parent = nullptr);
    void enterEvent(QEnterEvent* ev) override;
    void leaveEvent(QEvent* ev) override;
    void changeMode(bool flag);
private:
    QLabel* mask;
    bool isShow = false;
};

#endif // AVATARBUTTON_H
