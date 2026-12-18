#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {
class UserStatisticData {
    public:
    using ptr = std::shared_ptr<UserStatisticData>;
    UserStatisticData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis);
    UserStatistic::ptr getStatistic(const std::string &uid);
    void updatePlayCount(const std::string &uid, int count);
    void updateLikeCount(const std::string &uid, int count);
    void updateFollowedCount(const std::string &uid, int count);
    void updateFollowerCount(const std::string &uid, int count);

    private:
    // 1. 从数据库获取用户统计信息
    UserStatistic::ptr getStatisticFromDb(const std::string &uid);
    // 2. 从缓存获取用户统计信息
    UserStatistic::ptr getStatisticFromCache(const std::string &uid);
    // 3. 向缓存新增用户统计信息
    void insertToCache(const std::string &uid, const UserStatistic::ptr &us, sw::redis::Redis &redis);
    // 4. 更新缓存用户统计信息
    void updateToCache(const std::string &uid, const std::string &key, int count);
    std::string getCacheKey(const std::string &uid) const;

    private:
    static const int _cache_expire;
    static const std::string _cache_prefix;
    static const std::string _play_ckey;
    static const std::string _like_ckey;
    static const std::string _followed_ckey;
    static const std::string _follower_ckey;

    odb::transaction &_mtx;
    odb::database &_db;
    std::shared_ptr<sw::redis::Redis> _redis;
};

} // namespace vp_data