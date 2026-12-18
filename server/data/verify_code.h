#pragma once
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {
class VerifyCodeData {
    public:
    VerifyCodeData(const std::shared_ptr<sw::redis::Redis> &redis);
    void insert(const std::string &cid, const std::string &ssid, const std::string &code);
    void remove(const std::string &cid);
    VerifyCode::ptr get(const std::string &cid);

    private:
    // 1. 向缓存新增验证码
    void insertToCache(const std::string &cid, const std::string &ssid, const std::string &code);
    // 2. 从缓存删除验证码
    void removeFromCache(const std::string &cid);
    // 3. 从缓存获取验证码
    VerifyCode::ptr getFromCache(const std::string &cid);
    // 4. 获取缓存key
    std::string getCacheKey(const std::string &cid) const;

    private:
    static const size_t _expire_time;
    static const std::string _cache_prefix;
    static const std::string _key_ssid;
    static const std::string _key_cid;
    static const std::string _key_code;

    std::shared_ptr<sw::redis::Redis> _redis;
};
} // namespace vp_data
