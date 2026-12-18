#include "user_statistic.h"
#include <common/error.h>
namespace vp_data {

const int UserStatisticData::_cache_expire = 1800;
const std::string UserStatisticData::_cache_prefix = "user_statistic_";
const std::string UserStatisticData::_play_ckey = "playCount";
const std::string UserStatisticData::_like_ckey = "likeCount";
const std::string UserStatisticData::_followed_ckey = "followedCount";
const std::string UserStatisticData::_follower_ckey = "followerCount";

static size_t parse_statistic(const std::unordered_map<std::string, std::string> &data, const std::string &field) {
    auto it = data.find(field);
    if (it == data.end() || it->second.empty()) return 0;
    try {
        return static_cast<size_t>(std::stoull(it->second));
    } catch (const std::exception &) {
        return 0;
    }
}

UserStatisticData::UserStatisticData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis)
    : _mtx(mtx), _db(_mtx.database()), _redis(redis) {}
std::string UserStatisticData::getCacheKey(const std::string &uid) const {
    return _cache_prefix + uid;
}

UserStatistic::ptr UserStatisticData::getStatistic(const std::string &uid) {
    try {
        auto user_statistic = getStatisticFromCache(uid);
        if (user_statistic) return user_statistic;

        user_statistic = getStatisticFromDb(uid);
        if (user_statistic) {
            auto rtx = _redis->transaction(false, false);
            auto redis = rtx.redis();
            insertToCache(uid, user_statistic, redis);
        }

        return user_statistic;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void UserStatisticData::updateLikeCount(const std::string &uid, int count) {
    try {
        updateToCache(uid, _like_ckey, count);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void UserStatisticData::updateFollowedCount(const std::string &uid, int count) {
    try {
        updateToCache(uid, _followed_ckey, count);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void UserStatisticData::updatePlayCount(const std::string &uid, int count) {
    try {
        updateToCache(uid, _play_ckey, count);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void UserStatisticData::updateFollowerCount(const std::string &uid, int count) {
    try {
        updateToCache(uid, _follower_ckey, count);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

// 1. 从数据库获取用户统计信息
UserStatistic::ptr UserStatisticData::getStatisticFromDb(const std::string &uid) {
    try {
        // 1.获取用户关注数量
        typedef odb::query<FollowedCount> FollowedQuery;
        auto followed_count = _db.query_one<FollowedCount>(FollowedQuery::follower_uid == uid);
        // 2.获取用户粉丝数量
        typedef odb::query<FollowerCount> FollowerQuery;
        auto follower_count = _db.query_one<FollowerCount>(FollowerQuery::followed_uid == uid);
        // 3.获取用户播放次数
        typedef odb::query<UserVideoPlayCount> PlayQuery;
        auto play_count = _db.query_one<UserVideoPlayCount>(PlayQuery::uploader_uid == uid);
        // 4.获取用户点赞次数
        typedef odb::query<UserVideoLikeCount> LikeQuery;
        auto like_count = _db.query_one<UserVideoLikeCount>(LikeQuery::VideoLike::user_id == uid);

        auto user_statistic = std::make_shared<UserStatistic>();
        if (followed_count)
            user_statistic->follow_count = followed_count->count;
        if (follower_count)
            user_statistic->follower_count = follower_count->count;
        if (play_count)
            user_statistic->video_play_count = play_count->count;
        if (like_count)
            user_statistic->video_like_count = like_count->count;
        return user_statistic;
    } catch (odb::exception &e) {
        ERR("从数据库获取用户统计信息失败：{}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 2. 从缓存获取用户统计信息
UserStatistic::ptr UserStatisticData::getStatisticFromCache(const std::string &uid) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        auto cache_key = getCacheKey(uid);
        std::unordered_map<std::string, std::string> cache_data;
        redis.hgetall(cache_key, std::inserter(cache_data, cache_data.end()));
        if (cache_data.empty())
            return nullptr;
        auto user_statistic = std::make_shared<UserStatistic>();
        user_statistic->video_play_count = parse_statistic(cache_data, _play_ckey);
        user_statistic->video_like_count = parse_statistic(cache_data, _like_ckey);
        user_statistic->follow_count = parse_statistic(cache_data, _followed_ckey);
        user_statistic->follower_count = parse_statistic(cache_data, _follower_ckey);
        return user_statistic;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取用户统计信息失败：{}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 3. 向缓存新增用户统计信息
void UserStatisticData::insertToCache(const std::string &uid, const UserStatistic::ptr &us, sw::redis::Redis &redis) {
    try {
        auto cache_key = getCacheKey(uid);
        std::unordered_map<std::string, std::string> cache_data;
        cache_data[_play_ckey] = std::to_string(us->video_play_count);
        cache_data[_like_ckey] = std::to_string(us->video_like_count);
        cache_data[_followed_ckey] = std::to_string(us->follow_count);
        cache_data[_follower_ckey] = std::to_string(us->follower_count);
        redis.hmset(cache_key, cache_data.begin(), cache_data.end());
        redis.expire(cache_key, _cache_expire);
    } catch (const sw::redis::Error &e) {
        ERR("向缓存新增用户统计信息失败：{}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 4. 更新缓存用户统计信息
void UserStatisticData::updateToCache(const std::string &uid, const std::string &ckey, int count) {
    auto cache_key = getCacheKey(uid);
    while (true) {
        try {
            auto rtx = _redis->transaction(false, false);
            auto redis = rtx.redis();
            redis.watch(cache_key);
            if (!redis.exists(cache_key)) {
                auto us = getStatisticFromDb(uid);
                if (us) insertToCache(uid, us, redis);
            }
            rtx.hincrby(cache_key, ckey, count);
            rtx.exec();
            break; // 事务执行成功,跳出循环
        } catch (const sw::redis::WatchError &e) {
            // 事务执行失败，原因有很多，当前最可能的原因：key值发生了改变
            ERR("向缓存事务执行更新时，key值监控异常：{}", e.what());
            // 继续循环,重新执行事务
            continue;
        } catch (const sw::redis::Error &e) {
            ERR("向缓存执行更新失败：{}:{}", uid, e.what());
            throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
}

} // namespace vp_data