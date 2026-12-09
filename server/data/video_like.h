#pragma once
#include <string>
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {
class VideoLikeData {
    public:
    VideoLikeData(odb::transaction &mtx);
    void insert(const std::string &user_id, const std::string &video_id);
    void cancel(const std::string &user_id, const std::string &video_id);
    void remove(const std::string &video_id);
    bool judge(const std::string &video_id, const std::string &user_id);

    private:
    odb::database &_db;
};
} // namespace vp_data