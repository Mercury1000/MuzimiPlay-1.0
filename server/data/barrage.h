#pragma once
#include <string>
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/log.h>
#include <common/error.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {

class BarrageData {
    public:
    using ptr = std::shared_ptr<BarrageData>;
    BarrageData(odb::transaction &mtx);

    void insert(Barrage &barrage);
    void remove(const std::string &video_id);
    std::vector<Barrage::ptr> list(const std::string &video_id);

    private:
    odb::database &_db;
};

} // namespace vp_data