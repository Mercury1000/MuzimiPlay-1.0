#include "user_identify_role.h"
#include <microservice_scaffold/util.h>
#include <common/error.h>

namespace vp_data {
const std::string UserIdentifyRoleData::_cache_prefix = "user_identify_role_";
const int UserIdentifyRoleData::_cache_expire = 3600;

UserIdentifyRoleData::UserIdentifyRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis)
    : _mtx(mtx), _db(_mtx.database()), _redis(redis) {}

UserIdentifyRoleData::UserIdentifyRoleData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync)
    : _mtx(mtx), _db(_mtx.database()), _redis(redis), _cache_sync(cache_sync) {
}
// 1. 新增用户身份角色关系
void UserIdentifyRoleData::insert(const std::string &uid, IdentifyType itype, RoleType rtype) {
    try {
        insertToDb(uid, itype, rtype);
        // 删除缓存
        removeFromCache(uid);
        // 同步缓存
        _cache_sync->sync(getCacheKey(uid));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 2. 删除用户身份角色关系
void UserIdentifyRoleData::remove(const std::string &uid, IdentifyType itype, RoleType rtype) {
    try {
        if (rtype == RoleType::UNKNOWN) {
            removeFromDb(uid, itype);
        } else if (itype == IdentifyType::UNKNOWN) {
            removeFromDb(uid, rtype);
        } else {
            removeFromDb(uid, itype, rtype);
        }
        // 删除缓存
        removeFromCache(uid);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 3. 获取用户身份角色关系
std::vector<UserIdentifyRole> UserIdentifyRoleData::list(const std::string &uid) {
    try {
        auto uirs = listFromCache(uid);
        if (uirs.size() > 0) {
            return uirs;
        }
        uirs = listFromDb(uid);
        if (uirs.empty())
            WRN("异常用户{}，身份角色关系缺失", uid);
        else
            insertToCache(uid, uirs);

        return uirs;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 4. 判断用户是否有指定身份
bool UserIdentifyRoleData::hasIdentify(const std::string &uid, IdentifyType itype) {
    try {
        auto uirs = list(uid);
        for (auto &uir : uirs) {
            if (uir.identify_type() == itype) {
                return true;
            }
        }
        return false;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 5. 判断用户是否有指定角色
bool UserIdentifyRoleData::hasRole(const std::string &uid, RoleType rtype) {
    try {
        auto uirs = list(uid);
        for (auto &uir : uirs) {
            if (uir.role_type() == rtype) {
                return true;
            }
        }
        return false;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

// 1. 向数据库新增用户身份角色关系
void UserIdentifyRoleData::insertToDb(const std::string &uid, IdentifyType itype, RoleType rtype) {
    try {
        UserIdentifyRole uir(uid, itype, rtype);
        _db.persist(uir);
    } catch (const odb::exception &e) {
        ERR("数据库新增用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 2. 从数据库删除用户身份角色关系
void UserIdentifyRoleData::removeFromDb(const std::string &uid, IdentifyType itype, RoleType rtype) {
    try {
        typedef odb::query<UserIdentifyRole> Query;
        _db.erase_query<UserIdentifyRole>(Query::user_id == uid && Query::identify_type == itype);
    } catch (const odb::exception &e) {
        ERR("数据库删除用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void UserIdentifyRoleData::removeFromDb(const std::string &uid, RoleType rtype) {
    try {
        typedef odb::query<UserIdentifyRole> Query;
        _db.erase_query<UserIdentifyRole>(Query::user_id == uid && Query::role_type == rtype);
    } catch (const odb::exception &e) {
        ERR("从数据库删除用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void UserIdentifyRoleData::removeFromDb(const std::string &uid, IdentifyType itype) {
    try {
        typedef odb::query<UserIdentifyRole> Query;
        _db.erase_query<UserIdentifyRole>(Query::user_id == uid && Query::identify_type == itype);
    } catch (const odb::exception &e) {
        ERR("从数据库删除用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 3. 从数据库获取用户身份角色关系
std::vector<UserIdentifyRole> UserIdentifyRoleData::listFromDb(const std::string &uid) {
    try {
        typedef odb::query<UserIdentifyRole> Query;
        typedef odb::result<UserIdentifyRole> Result;
        Result uirs(_db.query<UserIdentifyRole>(Query::user_id == uid));
        std::vector<UserIdentifyRole> list;
        for (auto it = uirs.begin(); it != uirs.end(); ++it) {
            list.push_back(*it);
        }
        return list;
    } catch (const odb::exception &e) {
        ERR("数据库查询用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 4. 向缓存新增用户身份角色关系
void UserIdentifyRoleData::insertToCache(const std::string &uid, const std::vector<UserIdentifyRole> &uirs) {
    try {
        std::string key = getCacheKey(uid);
        std::unordered_map<int, int> uir_map;
        for (auto &uir : uirs) {
            uir_map[(int)uir.identify_type()] = (int)uir.role_type();
        }
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        redis.hmset(key, uir_map.begin(), uir_map.end());
        redis.expire(key, std::chrono::seconds(_cache_expire + ms_scaff::util::RANDOM::number(0, _cache_expire)));
    } catch (const sw::redis::Error &e) {
        ERR("缓存新增用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 5. 从缓存删除用户身份角色关系
void UserIdentifyRoleData::removeFromCache(const std::string &uid) {
    try {
        // 1. 组装缓存key
        std::string key = getCacheKey(uid);
        // 2. 从缓存删除key
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        redis.del(key);
    } catch (const sw::redis::Error &e) {
        ERR("缓存删除用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 6. 从缓存获取用户身份角色关系
std::vector<UserIdentifyRole> UserIdentifyRoleData::listFromCache(const std::string &uid) {
    std::unordered_map<std::string, std::string> uir_map;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(uid);
        redis.hgetall(key, std::inserter(uir_map, uir_map.end()));
    } catch (const sw::redis::Error &e) {
        ERR("缓存查询用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
    try {
        std::vector<UserIdentifyRole> uirs;
        for (auto it = uir_map.begin(); it != uir_map.end(); ++it) {
            uirs.push_back(UserIdentifyRole(uid, (IdentifyType)std::stoi(it->first), (RoleType)std::stoi(it->second)));
        }
        return uirs;
    } catch (const std::exception &e) {
        ERR("解析缓存用户身份角色关系失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}

// 7. 获取缓存key
std::string UserIdentifyRoleData::getCacheKey(const std::string &uid) const {
    return _cache_prefix + uid;
}

} // namespace vp_data
