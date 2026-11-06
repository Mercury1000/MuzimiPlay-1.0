#ifndef STARTUPPAGE_H
#define STARTUPPAGE_H

#include <QDialog>
#include <QTimer>
class StartupPage : public QDialog
{
    Q_OBJECT
public:
    explicit StartupPage(QDialog *parent = nullptr);
    void startTimer();
    bool loginSuccess = false;
    bool loadUserInfoSuccess = false;
};

#endif // STARTUPPAGE_H
