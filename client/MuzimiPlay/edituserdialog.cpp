#include "edituserdialog.h"
#include "ui_edituserdialog.h"
#include "util.h"
#include "muzimiplayer.h"
#include "toast.h"
#include "model/datacenter.h"

EditUserDialog::EditUserDialog(QWidget *parent,const QString& text,model::AdminInfo& adminInfo)
    : QDialog(parent)
    , ui(new Ui::EditUserDialog)
    , adminInfo(adminInfo)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    ui->titleLabel->setText(text);

    //移动窗口位置，和主窗口左上角对齐--需要获取MuzimiPlayer，采用单例模式
    MuzimiPlayer* muzimiPlayer = MuzimiPlayer::getInstance();
    move(muzimiPlayer->mapToGlobal(QPoint(5,5)));

    //邮箱正则
    QRegularExpression regExp(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    QValidator* validator =new QRegularExpressionValidator(regExp,this);
    ui->emailEdit->setValidator(validator);
    ui->nameEdit->setMaxLength(16);

    //只能选择平台管理员
    ui->roleComboBox->addItem("平台管理员");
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

    //id不空说明是编辑，把管理员信息同步到编辑框
    if(!adminInfo.userId.isEmpty()){
        ui->emailEdit->setText(adminInfo.email);
        ui->nameEdit->setText(adminInfo.nickName);
        if(model::Enabled == adminInfo.userStatus){
            ui->startRadioBtn->setChecked(true);
        }else{
            ui->stopRadioBtn->setChecked(true);
        }
        ui->commentTextEdit->setPlainText(adminInfo.remark);
    }

    connect(ui->submitBtn,&QPushButton::clicked,this,&EditUserDialog::onSubmitBtnClicked);
    connect(ui->cancelBtn,&QPushButton::clicked,this,&EditUserDialog::onCancelBtnClicked);
}

EditUserDialog::~EditUserDialog()
{
    delete ui;
}

void EditUserDialog::onSubmitBtnClicked()
{
    //校验邮箱是否正确
    if(!ui->emailEdit->hasAcceptableInput()){
        Toast::showMessage("管理员邮箱格式错误!");
        return;
    }

    adminInfo.email = ui->emailEdit->text();
    //只能选择平台管理员
    adminInfo.roleType = model::Admin;
    adminInfo.nickName = ui->nameEdit->text();

    model::UserStatus userStatus = model::Enabled;
    if(ui->stopRadioBtn->isChecked()){
        userStatus = model::Disabled;
    }

    //不能修改自己的状态
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo->userId == adminInfo.userId && userStatus != adminInfo.userStatus){
        Toast::showMessage("不能修改自己的状态");
        return;
    }

    adminInfo.userStatus = userStatus;
    adminInfo.remark = ui->commentTextEdit->toPlainText();
    isCommit = true;
    close();
}

bool EditUserDialog::getCommitResult() const
{
    return isCommit;
}

void EditUserDialog::setEmailEditReadOnly(bool isReadOnly)
{
    ui->emailEdit->setReadOnly(isReadOnly);
}

void EditUserDialog::onCancelBtnClicked()
{
    close();
}
