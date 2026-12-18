#include "permission_role.h"
#include <common/error.h>
namespace vp_data {
const std::string PermissionRoleData::_cache_prefix = "permission_role_";

PermissionRoleData::PermissionRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis)
    : _mtx(mtx), _db(_mtx.database()), _redis(redis) {}
PermissionRoleData::PermissionRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync)
    : _mtx(mtx), _db(_mtx.database()), _redis(redis), _cache_sync(cache_sync) {
}
void PermissionRoleData::insert(const std::string &url, RoleType role) {
    try {
        insertToDb(url, role);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void PermissionRoleData::insert(const std::string &url, std::vector<RoleType> roles) {
    try {
        for (auto role : roles) {
            insertToDb(url, role);
        }
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void PermissionRoleData::remove(const std::string &url, RoleType role) {
    try {
        removeFromDb(url, role);
        // 删除缓存
        removeFromCache(url);
        // 同步缓存
        _cache_sync->sync(getCacheKey(url));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void PermissionRoleData::remove(const std::string &url) {
    try {
        removeFromDb(url);
        // 删除缓存
        removeFromCache(url);
        // 同步缓存
        _cache_sync->sync(getCacheKey(url));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
std::unordered_set<RoleType> PermissionRoleData::list(const std::string &url) {
    try {
        auto roles = listFromCache(url);
        if (roles.size() > 0) {
            return roles;
        }
        roles = listFromDb(url);
        if (roles.size() > 0) {
            insertToCache(url, roles);
        }
        return roles;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void PermissionRoleData::insertToDb(const std::string &url, RoleType role) {
    try {
        OperatorRole operator_role(url, role);
        _db.persist(operator_role);
    } catch (const odb::exception &e) {
        ERR("数据库插入数据失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void PermissionRoleData::removeFromDb(const std::string &url, RoleType role) {
    try {
        typedef odb::query<OperatorRole> Query;
        _db.erase_query<OperatorRole>(Query::operator_url == url && Query::role_type == role);
    } catch (const odb::exception &e) {
        ERR("数据库删除数据失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void PermissionRoleData::removeFromDb(const std::string &url) {
    try {
        typedef odb::query<OperatorRole> Query;
        _db.erase_query<OperatorRole>(Query::operator_url == url);
    } catch (const odb::exception &e) {
        ERR("数据库删除数据失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
std::unordered_set<RoleType> PermissionRoleData::listFromDb(const std::string &url) {
    try {
        typedef odb::query<OperatorRole> Query;
        typedef odb::result<OperatorRole> Result;
        Result result(_db.query<OperatorRole>(Query::operator_url == url));
        std::unordered_set<RoleType> roles;
        for (const auto &operator_role : result) {
            roles.insert(operator_role.role_type());
        }
        return roles;
    } catch (const odb::exception &e) {
        ERR("数据库查询数据失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void PermissionRoleData::insertToCache(const std::string &url, const std::unordered_set<RoleType> &roles) {
    std::unordered_set<std::string> roles_str;
    for (auto role : roles) {
        roles_str.insert(std::to_string((int)role));
    }
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(url);
        redis.sadd(key, roles_str.begin(), roles_str.end());
    } catch (const sw::redis::Error &e) {
        ERR("缓存新增权限角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
void PermissionRoleData::removeFromCache(const std::string &url) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(url);
        redis.del(key);
    } catch (const sw::redis::Error &e) {
        ERR("缓存删除权限角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
std::unordered_set<RoleType> PermissionRoleData::listFromCache(const std::string &url) {
    std::unordered_set<std::string> roles_str;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(url);
        redis.smembers(key, std::inserter(roles_str, roles_str.end()));
    } catch (const sw::redis::Error &e) {
        ERR("缓存查询权限角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
    try {
        std::unordered_set<RoleType> roles;
        for (auto role_str : roles_str) {
            roles.insert((RoleType)std::stoi(role_str));
        }
        return roles;
    } catch (const std::exception &e) {
        ERR("解析缓存权限角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}

std::string PermissionRoleData::getCacheKey(const std::string &url) const {
    return _cache_prefix + url;
}
} // namespace vp_data
