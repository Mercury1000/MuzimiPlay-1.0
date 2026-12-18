#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"
#include <common/error.h>
#include <common/sync.h>

namespace vp_data {
class VideoCountData {
    public:
    using ptr = std::shared_ptr<VideoCountData>;
    VideoCountData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync);
    VideoCount::ptr getCount(const std::string &vid);
    void updateVideoPlayCount(const std::string &vid, int count);
    void updateVideoLikeCount(const std::string &vid, int count);
    static std::string getCacheKey(const std::string &vid);

    private:
    void updateVideoPlayCountToCache(const std::string &vid, int count);
    void updateVideoLikeCountToCache(const std::string &vid, int count);
    void updateCountToCache(const std::string &cache_key, const std::string &field, int count, sw::redis::Transaction &rtx, sw::redis::Redis &redis);
    VideoCount::ptr getCountFromDb(const std::string &vid);
    VideoCount::ptr getCountFromCache(const std::string &vid);
    void insertCountToCache(const std::string &vid, VideoCount::ptr &count);
    void removeCountFromCache(const std::string &vid);

    private:
    static const std::string _cache_prefix;
    static const std::string _key_play_count;
    static const std::string _key_like_count;

    odb::transaction &_mtx;
    odb::database &_db;
    std::shared_ptr<sw::redis::Redis> _redis;
    vp_sync::CacheSync::ptr _cache_sync;
};
} // namespace vp_data