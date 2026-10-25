#ifndef DATA_H
#define DATA_H
#include <QHash>


namespace model {

class KindAndTag
{
public:
    KindAndTag();
    const QList<QString> getAllKinds() const;
    const QList<QString> getTagsByKind(const QString& kind) const;
    const int getKindID(const QString& kind) const;
    const int getTagID(const QString &kind,const QString& tag) const;

private:
    QHash<QString,int> kindIds;
    QHash<QString,QHash<QString,int>> tagIds;
    static int id;
};

} //end model

#endif // DATA_H
