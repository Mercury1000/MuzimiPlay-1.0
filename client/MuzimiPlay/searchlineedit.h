#ifndef SEARCHLINEEDIT_H
#define SEARCHLINEEDIT_H

#include <QWidget>
#include <QLineEdit>
class SearchLineEdit : public QLineEdit
{
    Q_OBJECT
public:
    explicit SearchLineEdit(QWidget *parent = nullptr);
private slots:
    void onSearchBtnClicked();
signals:
    void searchVideos(const QString& text);
};

#endif // SEARCHLINEEDIT_H
