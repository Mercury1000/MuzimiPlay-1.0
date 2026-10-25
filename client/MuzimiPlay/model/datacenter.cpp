#include "datacenter.h"

namespace model
{
    DataCenter *DataCenter::instance = nullptr;
    DataCenter::~DataCenter()
    {
        delete kindAndTag;
    }

DataCenter *DataCenter::getInstance()
    {
        if(instance==nullptr)
        {
            instance = new DataCenter();
        }
        return instance;
    }

    const KindAndTag *DataCenter::getKindAndTagPtr()
    {
        if(kindAndTag==nullptr)
            kindAndTag = new KindAndTag();
        return kindAndTag;
    }

    DataCenter::DataCenter(QObject *parent)
        : QObject{parent}
    {}
}
