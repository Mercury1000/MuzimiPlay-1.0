#include "svc_sync.h"

namespace svc_file {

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
} // namespace svc_file