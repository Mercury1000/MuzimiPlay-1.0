#include "edituserdialog.h"
#include "ui_edituserdialog.h"
#include "util.h"
#include "muzimiplayer.h"

EditUserDialog::EditUserDialog(QWidget *parent,const QString& text)
    : QDialog(parent)
    , ui(new Ui::EditUserDialog)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    ui->titleLabel->setText(text);

    //移动窗口位置，和主窗口左上角对齐--需要获取MuzimiPlayer，采用单例模式
    MuzimiPlayer* muzimiPlayer = MuzimiPlayer::getInstance();
    move(muzimiPlayer->mapToGlobal(QPoint(5,5)));

    //手机号正则
    QRegularExpression regExp("^1\\d{10}$");
    QValidator* validator =new QRegularExpressionValidator(regExp,this);
    ui->phoneEdit->setValidator(validator);

    //添加管理员角色
    ui->roleComboBox->addItem("平台管理员");
    ui->roleComboBox->addItem("超级管理员");
    ui->roleComboBox->setCurrentIndex(0);

    //编辑框内容改变
    connect(ui->commentTextEdit,&QPlainTextEdit::textChanged,this,[=]{
        QString text =ui->commentTextEdit->toPlainText();
        int wordCount = text.length();
        if(wordCount > 10)
        {
            wordCount=10;
            ui->commentTextEdit->setPlainText(text.mid(0,10));
            //光标移到末尾
            QTextCursor cursor =ui->commentTextEdit->textCursor();
            cursor.movePosition(QTextCursor::End,QTextCursor::MoveAnchor);
            ui->commentTextEdit->setTextCursor(cursor);
        }
        ui->wordCount->setText(QString::number(wordCount)+"/10");
    });

    connect(ui->submitBtn,&QPushButton::clicked,this,&EditUserDialog::onSubmitBtnClicked);
    connect(ui->cancelBtn,&QPushButton::clicked,this,&EditUserDialog::onCancelBtnClicked);
}

EditUserDialog::~EditUserDialog()
{
    delete ui;
}

void EditUserDialog::onSubmitBtnClicked()
{
    LOG() << "提交管理员信息";
}

void EditUserDialog::onCancelBtnClicked()
{
    close();
}
