#ifndef NEWPASSWORDDIALOG_H
#define NEWPASSWORDDIALOG_H

#include <QWidget>
#include <QDialog>
namespace Ui {
class NewPasswordDialog;
}

class NewPasswordDialog : public QDialog
{
    Q_OBJECT

public:
    explicit NewPasswordDialog(QWidget *parent = nullptr);
    ~NewPasswordDialog();
    const QString& getPassword() const;
private:
    void onSubmitBtnClicked();
    QString passwordValid(const QString& passwd);
    void onEditingFinished();
    bool checkPasswordEdit();
private:
    Ui::NewPasswordDialog *ui;
    QString passwd;
};

#endif // NEWPASSWORDDIALOG_H
