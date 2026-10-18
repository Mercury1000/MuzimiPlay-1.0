#ifndef AVATARBUTTON_H
#define AVATARBUTTON_H
#include <QPushButton>
#include <QLabel>
#include <QMouseEvent>
class AvatarButton : public QPushButton
{
    Q_OBJECT
public:
    explicit AvatarButton(QWidget *parent = nullptr);
    void enterEvent(QEnterEvent* ev) override;
    void leaveEvent(QEvent* ev) override;
    void changeMode(bool flag);
private:
    QLabel* mask;
    bool isShow;
};

#endif // AVATARBUTTON_H
