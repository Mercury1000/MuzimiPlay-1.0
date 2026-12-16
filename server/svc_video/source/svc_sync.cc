#include "svc_sync.h"
#include <video_count.h>
#include <video.h>
#include "data-odb.hxx"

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

    for (int i = 0; i < msg.video_id_size(); ++i) {
        std::string vid = msg.video_id(i);
        // 监控的key值发生变化时需要重试，最多重试3次
        for (int retry = 0; retry < 3; retry++) {
            try {
                DBG("收到缓存同步数据库消息，视频ID:{}", vid);
                std::string key = vp_data::VideoCountData::getCacheKey(vid);
                {
                    // 事务控制块：限定连接占用范围，避免调用_delete_cache->sync时重复占用连接池
                    auto rtx = _redis->transaction(false, false);
                    auto redis = rtx.redis();
                    // 1. 对数据进行监控
                    redis.watch(key);
                    // 2. 获取缓存中的视频统计数据
                    std::unordered_map<std::string, std::string> count;
                    redis.hgetall(key, std::inserter(count, count.end()));
                    if (count.empty()) {
                        WRN("视频ID对应视频播放量不存在: {}", vid);
                        break;
                    }
                    size_t play_count = 0;
                    auto count_it = count.find("playCount");
                    if (count_it != count.end() && !count_it->second.empty()) {
                        try {
                            play_count = static_cast<size_t>(std::stoull(count_it->second));
                        } catch (const std::exception &) {
                            play_count = 0;
                        }
                    }

                    // 3. 从数据库获取视频元信息
                    odb::transaction mtx(_db->begin());
                    vp_data::VideoDBData vdb(mtx);
                    vp_data::Video::ptr video;
                    try {
                        video = vdb.get(vid);
                    } catch (const vp_error::VpException &e) {
                        if (e.error() == vp_error::VpError::VIDEO_NOT_FOUND) {
                            WRN("视频ID对应视频元信息不存在: {}", vid);
                            break;
                        }
                        throw;
                    }
                    // 4. 同步播放量字段
                    video->set_play_count(play_count);
                    vdb.set(video);
                    // 5. 删除缓存数据
                    // 这里必须使用事务来执行删除缓存操作 -- 事务执行期间，如果缓存发生改变会抛异常重新处理
                    rtx.del(key).exec();
                    // 6. 提交数据库事务
                    mtx.commit();
                }
                // 7. 发布延迟删除消息
                _delete_cache->sync(key);
                break;
            } catch (const sw::redis::WatchError &e) {
                // key值监控异常，重新执行
                ERR("缓存同步失败，key值监控异常：{}", e.what());
                continue;
            } catch (const std::exception &e) {
                // 消费失败不能抛出异常，否则异常会逃逸到消息队列线程，导致进程终止
                ERR("缓存同步失败: {}", e.what());
                break;
            }
        }
    }
}

} // namespace svc_video