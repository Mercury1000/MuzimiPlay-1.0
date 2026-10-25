#ifndef DATACENTER_H
#define DATACENTER_H

#include <QObject>
#include "data.h"

namespace model {
class DataCenter : public QObject
{
    Q_OBJECT

public:
    ~DataCenter();
    static DataCenter* getInstance();
    const KindAndTag* getKindAndTagPtr() ;
private:
    explicit DataCenter(QObject *parent = nullptr);
private:
    static DataCenter* instance;
    KindAndTag* kindAndTag=nullptr;
};

} //model end
#endif // DATACENTER_H
