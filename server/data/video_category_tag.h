#pragma once
#include <string>
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {

class VideoCategoryTagData {
    public:
    using ptr = std::shared_ptr<VideoCategoryTagData>;
    VideoCategoryTagData(odb::transaction &mtx);

    void insert(const std::string &video_id, size_t category_id, size_t tag_id);
    void remove(const std::string &video_id);
    void getCategoryTags(const std::string &video_id, size_t &category_id, std::vector<size_t> &tag_ids);

    private:
    odb::database &_db;
};

} // namespace vp_data