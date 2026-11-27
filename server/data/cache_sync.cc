#include "cache_sync.h"
#include <message.pb.h>
#include <microservice_scaffold/log.h>

namespace vp_data {
CacheSync::CacheSync(ms_scaff::mq::MQClient::ptr &mq_client, sw::redis::Redis &redis) : _redis(redis) {
    ms_scaff::mq::declare_settings settings = {
        .exchange_type = ms_scaff::mq::DELAYED, .exchange = "delete_cache_exchange", .queue = "delete_cache_queue", .binding_key = "delete_cache_key", .delayed_ttl = 3000};
    _publisher = std::make_shared<ms_scaff::mq::Publisher>(mq_client, settings);
    _subscriber = std::make_shared<ms_scaff::mq::Subscriber>(mq_client, settings);
    _subscriber->consume(std::bind(&CacheSync::onMessage, this, std::placeholders::_1, std::placeholders::_2));
}

bool CacheSync::syncCache(const std::vector<std::string> &keys) {
    if (keys.empty()) {
        return false;
    }
    api_message::DeleteCacheMsg msg;
    auto rtx = _redis.transaction(false, false);
    auto redis = rtx.redis();
    for (const auto &key : keys) {
        // 第一次删除缓存
        redis.del(key);
        msg.add_key(key);
    }
    return _publisher->publish(msg.SerializeAsString());
}

void CacheSync::onMessage(const char *data, size_t len) {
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

} // namespace vp_data