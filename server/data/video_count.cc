#include "video_count.h"

namespace vp_data {
const std::string VideoCountData::_cache_prefix = "video_count_";
const std::string VideoCountData::_key_play_count = "playCount";
const std::string VideoCountData::_key_like_count = "likeCount";
static const int CACHE_EXPIRE_SECONDS = 600;

// 计数字段是无符号类型，增量为负数时需要做保护，避免下溢成超大值
static size_t add_count(size_t origin, int delta) {
    long long value = static_cast<long long>(origin) + delta;
    if (value < 0) value = 0;
    return static_cast<size_t>(value);
}

// 从缓存中安全地读取计数字段，字段缺失或者内容非法时返回0
static size_t get_count(const std::unordered_map<std::string, std::string> &data, const std::string &field) {
    auto it = data.find(field);
    if (it == data.end() || it->second.empty()) return 0;
    try {
        return static_cast<size_t>(std::stoull(it->second));
    } catch (const std::exception &) {
        return 0;
    }
}

VideoCountData::VideoCountData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync)
    : _mtx(mtx), _db(mtx.database()), _redis(redis), _cache_sync(cache_sync) {
}

VideoCount::ptr VideoCountData::getCount(const std::string &vid) {
    try {
        VideoCount::ptr count = getCountFromCache(vid);
        if (count)
            return count;

        count = getCountFromDb(vid);
        insertCountToCache(vid, count);
        return count;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void VideoCountData::updateVideoPlayCount(const std::string &vid, int count) {
    try {
        updateVideoPlayCountToCache(vid, count);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void VideoCountData::updateVideoLikeCount(const std::string &vid, int count) {
    try {
        updateVideoLikeCountToCache(vid, count);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

VideoCount::ptr VideoCountData::getCountFromDb(const std::string &vid) {
    try {
        VideoCount::ptr videoCount = std::make_shared<VideoCount>();
        typedef odb::query<VideoPlayCount> playQuery;
        auto play_res(_db.query_one<VideoPlayCount>(playQuery::video_id == vid));
        if (play_res)
            videoCount->play_count = play_res->count;

        typedef odb::query<VideoLikeCount> likeQuery;
        auto like_res(_db.query_one<VideoLikeCount>(likeQuery::video_id == vid));
        if (like_res)
            videoCount->like_count = like_res->count;

        return videoCount;
    } catch (const odb::exception &e) {
        ERR("从数据库获取视频统计信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
VideoCount::ptr VideoCountData::getCountFromCache(const std::string &vid) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string cache_key = getCacheKey(vid);
        std::unordered_map<std::string, std::string> data;
        redis.hgetall(cache_key, std::inserter(data, data.end()));
        if (data.empty())
            return nullptr;

        size_t play_count = get_count(data, _key_play_count);
        size_t like_count = get_count(data, _key_like_count);

        VideoCount::ptr videoCount = std::make_shared<VideoCount>();
        videoCount->play_count = play_count;
        videoCount->like_count = like_count;
        return videoCount;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取视频统计信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
void VideoCountData::insertCountToCache(const std::string &vid, VideoCount::ptr &count) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string cache_key = getCacheKey(vid);
        std::unordered_map<std::string, std::string> data;
        data[_key_play_count] = std::to_string(count->play_count);
        data[_key_like_count] = std::to_string(count->like_count);
        redis.hmset(cache_key, data.begin(), data.end());
        redis.expire(cache_key, std::chrono::seconds(CACHE_EXPIRE_SECONDS));
    } catch (const sw::redis::Error &e) {
        ERR("新增视频统计信息到缓存失败: {}", e.what());
    }
}
void VideoCountData::removeCountFromCache(const std::string &vid) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        redis.del(getCacheKey(vid));
    } catch (const sw::redis::Error &e) {
        ERR("从缓存删除视频统计信息失败: {}", e.what());
    }
}

void VideoCountData::updateVideoPlayCountToCache(const std::string &vid, int count) {
    auto cache_key = getCacheKey(vid);
    while (true) {
        try {
            {
                auto rtx = _redis->transaction(false, false);
                auto redis = rtx.redis();
                redis.watch(cache_key);
                if (!redis.exists(cache_key)) {
                    // 如果缓存不存在，从数据库加载数据到缓存，然后再执行事务
                    auto video_count = getCountFromDb(vid);
                    if (video_count == nullptr) {
                        ERR("从数据库获取视频统计信息失败: {}", vid);
                        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
                    }
                    video_count->play_count = add_count(video_count->play_count, count);
                    std::unordered_map<std::string, std::string> data;
                    data[_key_play_count] = std::to_string(video_count->play_count);
                    data[_key_like_count] = std::to_string(video_count->like_count);
                    rtx.hmset(cache_key, data.begin(), data.end());
                    rtx.expire(cache_key, std::chrono::seconds(CACHE_EXPIRE_SECONDS));
                    rtx.exec();
                } else {
                    // 如果缓存存在，直接更新计数字段
                    updateCountToCache(cache_key, _key_play_count, count, rtx, redis);
                }
            }
            _cache_sync->sync(vid);
            break; // 事务执行成功,跳出循环
        } catch (const sw::redis::WatchError &e) {
            // 事务执行失败，原因有很多，当前最可能的原因：key值发生了改变
            ERR("向缓存事务执行更新视频播放次数时，key值监控异常：{}", e.what());
            // 继续循环,重新执行事务
            continue;
        } catch (const sw::redis::Error &e) {
            ERR("更新视频播放次数到缓存失败：{}:{}", vid, e.what());
            throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
}
void VideoCountData::updateVideoLikeCountToCache(const std::string &vid, int count) {
    auto cache_key = getCacheKey(vid);
    while (true) {
        try {
            {
                auto rtx = _redis->transaction(false, false);
                auto redis = rtx.redis();
                redis.watch(cache_key);
                if (!redis.exists(cache_key)) {
                    // 如果缓存不存在，从数据库加载数据到缓存，然后再执行事务
                    auto video_count = getCountFromDb(vid);
                    if (video_count == nullptr) {
                        ERR("从数据库获取视频统计信息失败: {}", vid);
                        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
                    }
                    video_count->like_count = add_count(video_count->like_count, count);
                    std::unordered_map<std::string, std::string> data;
                    data[_key_play_count] = std::to_string(video_count->play_count);
                    data[_key_like_count] = std::to_string(video_count->like_count);
                    rtx.hmset(cache_key, data.begin(), data.end());
                    rtx.expire(cache_key, std::chrono::seconds(CACHE_EXPIRE_SECONDS));
                    rtx.exec();
                } else {
                    // 如果缓存存在，直接更新计数字段
                    updateCountToCache(cache_key, _key_like_count, count, rtx, redis);
                }
            }
            _cache_sync->sync(vid);
            break; // 事务执行成功,跳出循环
        } catch (const sw::redis::WatchError &e) {
            // 事务执行失败，原因有很多，当前最可能的原因：key值发生了改变
            ERR("向缓存事务执行更新视频点赞信息时，key值监控异常：{}", e.what());
            // 继续循环,重新执行事务
            continue;
        } catch (const sw::redis::Error &e) {
            ERR("更新视频点赞信息到缓存失败：{}:{}", vid, e.what());
            throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
        }
    }
}

// 更新缓存中的计数字段，采用先读后写的方式，保证增量为负数时不会出现负值
void VideoCountData::updateCountToCache(const std::string &cache_key, const std::string &field, int count, sw::redis::Transaction &rtx, sw::redis::Redis &redis) {
    std::unordered_map<std::string, std::string> data;
    redis.hgetall(cache_key, std::inserter(data, data.end()));
    size_t value = add_count(get_count(data, field), count);
    std::unordered_map<std::string, std::string> update_data;
    update_data[field] = std::to_string(value);
    rtx.hmset(cache_key, update_data.begin(), update_data.end()).exec();
}

std::string VideoCountData::getCacheKey(const std::string &vid) {
    return _cache_prefix + vid;
}
} // namespace vp_data