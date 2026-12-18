#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/log.h>
#include <common/sync.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {

class UserIdentifyRoleData {
    public:
    using ptr = std::shared_ptr<UserIdentifyRoleData>;
    UserIdentifyRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis);
    UserIdentifyRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync);
    // 1. 新增用户身份角色关系
    void insert(const std::string &uid, IdentifyType itype, RoleType rtype);
    // 2. 删除用户身份角色关系
    void remove(const std::string &uid, IdentifyType itype, RoleType rtype = RoleType::UNKNOWN);
    // 3. 获取用户身份角色关系
    std::vector<UserIdentifyRole> list(const std::string &uid);
    // 4. 判断用户是否有指定身份
    bool hasIdentify(const std::string &uid, IdentifyType itype);
    // 5. 判断用户是否有指定角色
    bool hasRole(const std::string &uid, RoleType rtype);

    private:
    // 1. 向数据库新增用户身份角色关系
    void insertToDb(const std::string &uid, IdentifyType itype, RoleType rtype);
    // 2. 从数据库删除用户身份角色关系
    void removeFromDb(const std::string &uid, IdentifyType itype, RoleType rtype);
    void removeFromDb(const std::string &uid, RoleType rtype);
    void removeFromDb(const std::string &uid, IdentifyType itype);
    // 3. 从数据库获取用户身份角色关系
    std::vector<UserIdentifyRole> listFromDb(const std::string &uid);
    // 4. 向缓存新增用户身份角色关系
    void insertToCache(const std::string &uid, const std::vector<UserIdentifyRole> &uirs);
    // 5. 从缓存删除用户身份角色关系
    void removeFromCache(const std::string &uid);
    // 6. 从缓存获取用户身份角色关系
    std::vector<UserIdentifyRole> listFromCache(const std::string &uid);
    // 7. 获取缓存key
    std::string getCacheKey(const std::string &uid) const;

    private:
    static const std::string _cache_prefix;
    static const int _cache_expire;

    odb::transaction &_mtx;
    odb::database &_db;
    std::shared_ptr<sw::redis::Redis> _redis;
    vp_sync::CacheSync::ptr _cache_sync;
};

} // namespace vp_data
