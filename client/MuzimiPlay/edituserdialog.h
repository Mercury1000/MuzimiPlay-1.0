#ifndef EDITUSERDIALOG_H
#define EDITUSERDIALOG_H

#include <QDialog>
#include "model/data.h"

namespace Ui {
class EditUserDialog;
}

class EditUserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EditUserDialog(QWidget *parent,const QString& text,model::AdminInfo& adminInfo);
    ~EditUserDialog();
    //确认是否提交
    bool getCommitResult() const;
    //设置手机号编辑框是否只读
    void setPhoneEditReadOnly(bool isReadOnly = true);
private slots:
    void onSubmitBtnClicked();
    void onCancelBtnClicked();
private:
    Ui::EditUserDialog *ui;
    //保存管理员信息
    model::AdminInfo& adminInfo;
    //确认是否提交
    bool isCommit = false;
};

#endif // EDITUSERDIALOG_H
