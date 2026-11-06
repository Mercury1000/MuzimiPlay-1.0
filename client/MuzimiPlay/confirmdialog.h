#ifndef CONFIRMDIALOG_H
#define CONFIRMDIALOG_H

#include <QDialog>
#include <QLabel>

class ConfirmDialog : public QDialog
{
    Q_OBJECT
public:
    ConfirmDialog(QWidget* parent = nullptr);
    bool IsConfirm() const;
    void setText(const QString& text);
private:
    bool isConfirm = false;
    QLabel* textLabel;
};

#endif // CONFIRMDIALOG_H
