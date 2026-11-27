/*
基于消息队列进行封装：实现数据库到缓存的数据同步，实现双写策略
    1.将消息发布者和消息订阅者直接封装到一起，创建交换机和队列进行绑定
    2.对外提供一个缓存同步的接口(传入一个缓存key，内部发布删除消息)
    3.内部实现消息订阅，接收消息后删除缓存
*/
#pragma once
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/redis.h>

namespace vp_data {
class CacheSync {
    public:
    using ptr = std::shared_ptr<CacheSync>;
    CacheSync(ms_scaff::mq::MQClient::ptr &mq_client, sw::redis::Redis &redis);
    bool syncCache(const std::vector<std::string> &keys);

    private:
    void onMessage(const char *data, size_t len); // 收到消息的回调函数
    private:
    sw::redis::Redis &_redis;
    ms_scaff::mq::Publisher::ptr _publisher;
    ms_scaff::mq::Subscriber::ptr _subscriber;
};

class CacheSyncFactory {
    public:
    template <typename... Args>
    static CacheSync::ptr create(Args &&...args) {
        return std::make_shared<CacheSync>(std::forward<Args>(args)...);
    }
};
} // namespace vp_data