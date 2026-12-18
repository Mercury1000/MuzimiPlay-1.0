#include "muzimiplayserver.h"
#include <QApplication>
#include "httpserver.h"
#include "util.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    HttpServer* httpServer = HttpServer::getInstance();
    if(!httpServer->init())
    {
        LOG() << "http服务器启动失败";
        return -1;
    }
    LOG() << "http服务器启动成功";

    MuzimiPlayServer w;
    w.show();
    return QApplication::exec();
}
