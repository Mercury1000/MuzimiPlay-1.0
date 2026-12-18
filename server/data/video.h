#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/log.h>
#include "common/error.h"
#include <common/sync.h>
#include "data.h"
#include "data-odb.hxx"
#include <base.pb.h>

namespace vp_data {

class VideoData {

    public:
    VideoData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync);
    void insert(Video &video);
    void remove(const std::string &video_id);
    void update(Video::ptr &video);
    Video::ptr get(const std::string &video_id);
    Video::ptr getFromDb(const std::string &video_id);
    std::unordered_map<std::string, Video::ptr> list(std::vector<std::string> video_ids);

    private:
    void insertToDb(Video &video);
    void removeFromDb(const std::string &video_id);
    void updateToDb(Video::ptr &video);
    Video::ptr getVideoFromDb(const std::string &video_id);
    void insertToCache(Video::ptr &video);
    void removeFromCache(const std::string &video_id);
    Video::ptr getVideoFromCache(const std::string &video_id);
    std::string getCacheKey(const std::string &video_id);

    private:
    static const size_t _expire_time;
    static const std::string _cache_prefix;
    static const std::string _key_video_id;
    static const std::string _key_video_file_id;
    static const std::string _key_cover_file_id;
    static const std::string _key_upload_user_id;
    static const std::string _key_audit_user_id;
    static const std::string _key_video_title;
    static const std::string _key_video_desc;
    static const std::string _key_video_duration;
    static const std::string _key_video_size;
    static const std::string _key_online_time;
    static const std::string _key_video_status;
    odb::database &_db;
    std::shared_ptr<sw::redis::Redis> _redis;
    vp_sync::CacheSync::ptr _cache_sync;
};

class VideoDBData {
    public:
    VideoDBData(odb::transaction &mtx);
    Video::ptr get(const std::string &video_id);
    void set(Video::ptr &video);

    private:
    odb::database &_db;
};

} // namespace vp_data
