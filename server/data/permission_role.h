#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/log.h>
#include <common/sync.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {
class PermissionRoleData {
    public:
    using ptr = std::shared_ptr<PermissionRoleData>;
    PermissionRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis);
    PermissionRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync);
    // 1.新增权限角色关系
    void insert(const std::string &url, std::vector<RoleType> roles);
    void insert(const std::string &url, RoleType role);
    // 2.删除权限角色关系
    void remove(const std::string &url);                // 删除操作所有权限角色关系
    void remove(const std::string &url, RoleType role); // 删除操作指定角色角色关系
    // 3.获取操作指定角色的所有权限
    std::unordered_set<RoleType> list(const std::string &url);

    private:
    void insertToDb(const std::string &url, RoleType role);
    void removeFromDb(const std::string &url, RoleType role);
    void removeFromDb(const std::string &url);
    std::unordered_set<RoleType> listFromDb(const std::string &url);
    void insertToCache(const std::string &url, const std::unordered_set<RoleType> &roles);
    void removeFromCache(const std::string &url);
    std::unordered_set<RoleType> listFromCache(const std::string &url);
    std::string getCacheKey(const std::string &url) const;

    private:
    static const std::string _cache_prefix;

    odb::transaction &_mtx;
    odb::database &_db;
    std::shared_ptr<sw::redis::Redis> _redis;
    vp_sync::CacheSync::ptr _cache_sync;
};
} // namespace vp_data
