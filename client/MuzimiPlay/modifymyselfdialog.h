#ifndef MODIFYMYSELFDIALOG_H
#define MODIFYMYSELFDIALOG_H

#include <QWidget>
#include <QDialog>
namespace Ui {
class ModifyMyselfDialog;
}

class ModifyMyselfDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ModifyMyselfDialog(bool isModifyPassword, QWidget *parent = nullptr);
    ~ModifyMyselfDialog();
private slots:
    void onSubmitBtnClicked();
    void showPasswordDlg();
private:
    Ui::ModifyMyselfDialog *ui;
    QString newPassword;
};

#endif // MODIFYMYSELFDIALOG_H
