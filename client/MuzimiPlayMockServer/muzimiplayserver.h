#ifndef MUZIMIPLAYSERVER_H
#define MUZIMIPLAYSERVER_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class MuzimiPlayServer;
}
QT_END_NAMESPACE

class MuzimiPlayServer : public QWidget
{
    Q_OBJECT

public:
    explicit MuzimiPlayServer(QWidget *parent = nullptr);
    ~MuzimiPlayServer() override;

private:
    Ui::MuzimiPlayServer *ui;
};
#endif // MUZIMIPLAYSERVER_H
