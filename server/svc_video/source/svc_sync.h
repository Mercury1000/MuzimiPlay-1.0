/*
基于消息队列进行封装：实现数据库到缓存的数据同步，实现双写策略
    1.将消息发布者和消息订阅者直接封装到一起，创建交换机和队列进行绑定
    2.对外提供一个缓存同步的接口(传入一个缓存key，内部发布删除消息)
    3.内部实现消息订阅，接收消息后删除缓存
*/
#pragma once
#include <common/sync.h>
#include <common/error.h>
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/log.h>
#include <microservice_scaffold/redis.h>
#include <message.pb.h>

namespace svc_video {

class CacheDelete : public vp_sync::CacheSync {
    public:
    using ptr = std::shared_ptr<CacheDelete>;
    CacheDelete(ms_scaff::mq::MQClient::ptr &mq_client, sw::redis::Redis &redis, const ms_scaff::mq::declare_settings &settings);
    void sync(const std::string &key) override;

    private:
    void callback(const char *data, size_t len); // 收到消息的回调函数
    private:
    sw::redis::Redis &_redis;
    ms_scaff::mq::Publisher::ptr _publisher;
    ms_scaff::mq::Subscriber::ptr _subscriber;
};

class CacheToDB : public vp_sync::CacheSync {
    public:
    using ptr = std::shared_ptr<CacheToDB>;
    CacheToDB(const std::shared_ptr<odb::database> &db,
              const std::shared_ptr<sw::redis::Redis> &redis,
              vp_sync::CacheSync::ptr &delete_cache,
              ms_scaff::mq::MQClient::ptr &mq_client,
              const ms_scaff::mq::declare_settings &settings);
    void sync(const std::string &vid) override;

    private:
    void callback(const char *data, size_t len); // 收到消息的回调函数

    private:
    const std::shared_ptr<odb::database> &_db;
    const std::shared_ptr<sw::redis::Redis> &_redis;
    ms_scaff::mq::Publisher::ptr _publisher;
    ms_scaff::mq::Subscriber::ptr _subscriber;
    vp_sync::CacheSync::ptr _delete_cache;
};

} // namespace svc_video