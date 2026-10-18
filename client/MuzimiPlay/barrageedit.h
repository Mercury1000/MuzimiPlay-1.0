#ifndef BARRAGEEDIT_H
#define BARRAGEEDIT_H

#include <QLineEdit>
#include <QPushButton>
#include "ripplepushbutton.h"
class BarrageEdit : public QLineEdit
{
    Q_OBJECT
public:
    BarrageEdit(QWidget* parent=nullptr);
    void onSendBtnClicked();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    RipplePushButton* sendBtn;
};

#endif // BARRAGEEDIT_H
