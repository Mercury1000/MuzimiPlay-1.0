#ifndef EDITUSERDIALOG_H
#define EDITUSERDIALOG_H

#include <QDialog>

namespace Ui {
class EditUserDialog;
}

class EditUserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EditUserDialog(QWidget *parent = nullptr,const QString& text="新增后台用户");
    ~EditUserDialog();
private slots:
    void onSubmitBtnClicked();
    void onCancelBtnClicked();
private:
    Ui::EditUserDialog *ui;
};

#endif // EDITUSERDIALOG_H
