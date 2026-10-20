#ifndef PAGEBUTTON_H
#define PAGEBUTTON_H

#include <QWidget>
#include <QPushButton>

class PageButton : public QPushButton
{
    Q_OBJECT
public:
    explicit PageButton(int pageNum,QWidget *parent = nullptr);
    void setActive(bool active);
    void setFolded(bool folded);
    void setPage(int pageNum);

    bool getActive() const;
    bool getFolded() const;
    int  getPage() const;

private:
    int pageNum;
    bool isActiveBtn = false;
    bool isFoldedBtn = false;
};

#endif // PAGEBUTTON_H
