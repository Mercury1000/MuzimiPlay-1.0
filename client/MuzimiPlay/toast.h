#ifndef TOAST_H
#define TOAST_H

#include <QWidget>
#include <QDialog>

class Toast : public QDialog
{
    Q_OBJECT
public:
    Toast(const QString& text);
    Toast(const QString& text,QWidget* widget);

    static void showMessage(const QString& text);
    static void showMessage(const QString& text,QWidget* widget);
private:
    void initUI(const QString& text);
};

#endif // TOAST_H
