#include "svc_sync.h"
#include <video_count.h>
#include <video.h>

namespace svc_video {

CacheDelete::CacheDelete(ms_scaff::mq::MQClient::ptr &mq_client, sw::redis::Redis &redis, const ms_scaff::mq::declare_settings &settings) : _redis(redis) {
    _publisher = std::make_shared<ms_scaff::mq::Publisher>(mq_client, settings);
    _subscriber = std::make_shared<ms_scaff::mq::Subscriber>(mq_client, settings);
    _subscriber->consume(std::bind(&CacheDelete::callback, this, std::placeholders::_1, std::placeholders::_2));
}

void CacheDelete::sync(const std::string &key) {
    try {
        if (key.empty()) {
            throw vp_error::VpException(vp_error::VpError::INVALID_CACHE_KEY);
        }
        api_message::DeleteCacheMsg msg;
        auto rtx = _redis.transaction(false, false);
        auto redis = rtx.redis();
        redis.del(key);
        msg.add_key(key);
        if (!_publisher->publish(msg.SerializeAsString())) {
            ERR("发布缓存同步消息失败");
            throw vp_error::VpException(vp_error::VpError::MQ_OP_FAILED);
        }
    } catch (const vp_error::VpException &e) {
        throw e;
    } catch (const std::exception &e) {
        ERR("发布缓存同步消息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

void CacheDelete::callback(const char *data, size_t len) {
    // 1.解析消息
    api_message::DeleteCacheMsg msg;
    if (!msg.ParseFromArray(data, len)) {
        ERR("解析缓存同步消息失败");
        return;
    }
    // 2.第二次删除缓存
    auto rtx = _redis.transaction(false, false);
    auto redis = rtx.redis();
    int sz = msg.key_size();
    for (int i = 0; i < sz; ++i) {
        redis.del(msg.key(i));
        DBG("收到缓存同步消息，删除缓存Key:{}", msg.key(i));
    }
}

CacheToDB::CacheToDB(const std::shared_ptr<odb::database> &db,
                     const std::shared_ptr<sw::redis::Redis> &redis,
                     vp_sync::CacheSync::ptr &delete_cache,
                     ms_scaff::mq::MQClient::ptr &mq_client,
                     const ms_scaff::mq::declare_settings &settings) : _db(db), _redis(redis), _delete_cache(delete_cache) {
    _publisher = std::make_shared<ms_scaff::mq::Publisher>(mq_client, settings);
    _subscriber = std::make_shared<ms_scaff::mq::Subscriber>(mq_client, settings);
    _subscriber->consume(std::bind(&CacheToDB::callback, this, std::placeholders::_1, std::placeholders::_2));
}

void CacheToDB::sync(const std::string &vid) {
    try {
        api_message::CacheToDBMsg msg;
        msg.add_video_id(vid);
        if (!_publisher->publish(msg.SerializeAsString())) {
            ERR("发布缓存同步数据库消息失败");
            throw vp_error::VpException(vp_error::VpError::MQ_OP_FAILED);
        }
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void CacheToDB::callback(const char *data, size_t len) {
    // 1.解析消息
    api_message::CacheToDBMsg msg;
    if (!msg.ParseFromArray(data, len)) {
        ERR("解析缓存同步消息失败");
        return;
    }

    odb::transaction mtx(_db->begin());
    auto rtx = _redis->transaction(false, false);
    auto redis = rtx.redis();
    auto &mysql = mtx.database();

    for (int i = 0; i < msg.video_id_size(); ++i) {
        std::string vid = msg.video_id(i);
        while (true) {
            try {
                DBG("收到缓存同步数据库消息，视频ID:{}", vid);
                std::string key = vp_data::VideoCountData::getCacheKey(vid);
                // 1. 对数据进行监控
                redis.watch(key);
                // 2. 获取缓存中的视频统计数据
                std::unordered_map<std::string, std::string> count;
                redis.hgetall(key, std::inserter(count, count.end()));
                if (count.empty()) {
                    WRN("视频ID对应视频播放量不存在: {}", vid);
                    continue;
                }
                size_t play_count = std::stoi(count["playCount"]);

                // 3. 从数据库获取视频元信息
                vp_data::VideoData vd(mtx, rtx, _delete_cache);
                auto video = vd.getFromDb(vid);
                if (video == nullptr) {
                    WRN("视频ID对应视频元信息不存在: {}", vid);
                    continue;
                }
                // 4. 同步播放量字段
                video->set_play_count(play_count);
                vd.update(video);
                mtx.commit();
                // 5. 删除缓存数据
                // 这里必须使用事务来执行删除缓存操作 -- 事务执行期间，如果缓存发生改变会抛异常重新处理
                rtx.del(key).exec();

                // 6. 发布延迟删除消息
                _delete_cache->sync(key);
                break;
            } catch (const vp_error::VpException &e) {
                throw e;
            } catch (const std::exception &e) {
                ERR("缓存同步失败: {}", e.what());
                throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
            }
        }
    }
}

} // namespace svc_video