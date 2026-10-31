#include "muzimiplayserver.h"
#include "ui_muzimiplayserver.h"

MuzimiPlayServer::MuzimiPlayServer(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MuzimiPlayServer)
{
    ui->setupUi(this);
}

MuzimiPlayServer::~MuzimiPlayServer()
{
    delete ui;
}
