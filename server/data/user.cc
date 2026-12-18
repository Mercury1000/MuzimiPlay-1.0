#include "user.h"
#include <common/error.h>
#include <microservice_scaffold/util.h>

namespace vp_data {
const size_t UserData::_expire_time = 3600;
const std::string UserData::_cache_prefix = "key_user_";
const std::string UserData::_key_user_id = "userId";
const std::string UserData::_key_nickname = "nickname";
const std::string UserData::_key_bak_nickname = "bakname";
const std::string UserData::_key_phone = "phone";
const std::string UserData::_key_email = "email";
const std::string UserData::_key_avatar = "avatarFileId";
const std::string UserData::_key_status = "userStatus";
const std::string UserData::_key_remark = "userMemo";
const std::string UserData::_key_reg_time = "userCTime";
UserData::UserData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync)
    : _mtx(mtx), _db(_mtx.database()), _redis(redis), _cache_sync(cache_sync) {}

// 新增用户信息（用户ID，邮箱）
void UserData::insert(const std::string &uid, const std::string email) {
    try {
        insertToDb(uid, email);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 邮箱是否已注册指定身份
bool UserData::isExist(const std::string &email,
                       const IdentifyType type) {
    try {
        return getUserByTypeFromDb(email, type) ? true : false;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 用户密码验证(注：用户名-邮箱/昵称/备用昵称/手机号&密码)
User::ptr UserData::verify(const std::string &username, const std::string &passwd) {
    User::ptr user = nullptr;
    try {
        user = getUserByEmail(username);
        if (user && user->password())
            return user->password().get() == passwd ? user : nullptr;

        user = getUserByNicknameFromDb(username);
        if (user && user->password())
            return user->password().get() == passwd ? user : nullptr;

        user = getUserByBaknameFromDb(username);
        if (user && user->password())
            return user->password().get() == passwd ? user : nullptr;

        user = getUserByPhoneFromDb(username);
        if (user && user->password())
            return user->password().get() == passwd ? user : nullptr;

        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
    return nullptr;
}
// 通过用户ID获取用户信息
User::ptr UserData::getUser(const std::string &uid) {
    try {
        auto user = getUserFromCache(uid);
        if (user)
            return user;
        user = getUserByIdFromDb(uid);
        if (user)
            insertToCache(user);
        return user;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 根据用户ID获取用户信息列表（注：用于视频列表获取的时候）
std::unordered_map<std::string, User::ptr> UserData::getListById(
    const std::unordered_set<std::string> &uids) {
    try {
        std::unordered_map<std::string, User::ptr> user_map;
        for (const auto &uid : uids) {
            auto user = getUser(uid);
            if (user)
                user_map[uid] = user;
        }
        return user_map;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

// 获取指定状态及身份的用户信息列表及总量
StatusIdentifyUserList::ptr UserData::getIdentifyUserList(
    const UserStatus status, const IdentifyType identify,
    const size_t page, const size_t size) {
    try {
        return getIdentifyUserListFromDb(status, identify, page, size);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 修改头像(返回原来的头像文件ID，用于发布文件删除消息)
std::optional<std::string> UserData::updateAvatar(
    const std::string &uid, const std::string &avatar_fid) {
    try {
        // 1. 从数据库获取用户信息
        auto user = getUserByIdFromDb(uid);
        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        // 2. 更新用户头像
        auto p_old_avatar = user->avatar();
        std::string old_avatar;
        if (p_old_avatar)
            old_avatar = p_old_avatar.get();
        user->set_avatar(avatar_fid);
        updateToDb(user);
        // 3. 缓存同步
        _cache_sync->sync(getCacheKey(uid));
        // 4. 返回原来的头像文件ID
        return old_avatar;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 修改用户状态
void UserData::updateStatus(const std::string &uid, const UserStatus status) {
    try {
        // 1. 从数据库获取用户信息
        auto user = getUserByIdFromDb(uid);
        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        // 2. 更新用户状态
        user->set_status(status);
        updateToDb(user);
        // 3. 缓存同步
        _cache_sync->sync(getCacheKey(uid));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 修改昵称
void UserData::updateNickname(const std::string &uid, const std::string &nickname) {
    try {
        // 1. 从数据库获取用户信息
        auto user = getUserByIdFromDb(uid);
        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        // 2. 更新用户昵称
        user->set_nickname(nickname);
        updateToDb(user);
        // 3. 缓存同步
        _cache_sync->sync(getCacheKey(uid));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 修改密码
void UserData::updatePasswd(const std::string &uid, const std::string &passwd) {
    try {
        // 1. 从数据库获取用户信息
        auto user = getUserByIdFromDb(uid);
        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        // 2. 更新用户密码
        user->set_password(passwd);
        updateToDb(user);
        // 3. 缓存同步
        _cache_sync->sync(getCacheKey(uid));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 判断用户是否是启用状态（注：用于管理员各项操作）
bool UserData::isEnable(const std::string &uid) {
    try {
        auto user = getUser(uid);
        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        return user->status() == UserStatus::ENABLE;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 修改管理员
void UserData::updateAdmin(const std::string &uid,
                           const std::string &bakname,
                           const std::string &remark, UserStatus status) {
    try {
        auto user = getUserByIdFromDb(uid);
        if (!user)
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        // 2. 更新用户昵称
        user->set_bakname(bakname);
        // 3. 更新用户备注
        user->set_remark(remark);
        // 4. 更新用户状态
        user->set_status(status);
        updateToDb(user);
        // 5. 缓存同步
        _cache_sync->sync(getCacheKey(uid));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
// 通过邮箱获取用户（管理员）信息
User::ptr UserData::getUserByEmail(const std::string &email) {
    try {
        auto user = getUserByEmailFromDb(email);
        return user;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

// 1. 向数据库新增用户信息
void UserData::insertToDb(const std::string &uid, const std::string email) {
    try {
        User user(uid, email);
        _db.persist(user);
    } catch (const odb::exception &e) {
        ERR("数据库新增用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 2. 通过身份类型和邮箱获取用户信息
User::ptr UserData::getUserByTypeFromDb(const std::string &email,
                                        const IdentifyType type) {
    try {
        typedef odb::query<StatusIdentifyUser> Query;
        StatusIdentifyUser *res = _db.query_one<StatusIdentifyUser>(
            Query::User::email == email && Query::UserIdentifyRole::identify_type == type);
        if (!res)
            return nullptr;
        return User::ptr(res->user);
    } catch (const odb::exception &e) {
        ERR("数据库通过身份类型和邮箱获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 2. 通过用户ID从数据库获取用户信息（注：定义视图结构）
User::ptr UserData::getUserByIdFromDb(const std::string &uid) {
    try {
        typedef odb::query<UserPtr> Query;
        UserPtr *res = _db.query_one<UserPtr>(Query::user_id == uid);
        if (!res)
            return nullptr;
        return User::ptr(res->user);
    } catch (const odb::exception &e) {
        ERR("数据库通过用户ID获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 3. 通过邮箱从数据库获取用户信息
User::ptr UserData::getUserByEmailFromDb(const std::string &email) {
    try {
        typedef odb::query<User> Query;
        return User::ptr(_db.query_one<User>(Query::email == email));
    } catch (const odb::exception &e) {
        ERR("数据库通过邮箱获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 4. 通过手机号从数据库获取用户信息
User::ptr UserData::getUserByPhoneFromDb(const std::string &phone) {
    try {
        typedef odb::query<User> Query;
        return User::ptr(_db.query_one<User>(Query::phone == phone));
    } catch (const odb::exception &e) {
        ERR("数据库通过手机号获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 5. 通过昵称从数据库获取用户信息
User::ptr UserData::getUserByNicknameFromDb(const std::string &nickname) {
    try {
        typedef odb::query<User> Query;
        return User::ptr(_db.query_one<User>(Query::nickname == nickname));
    } catch (const odb::exception &e) {
        ERR("数据库通过昵称获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 6. 通过备用名从数据库获取用户信息
User::ptr UserData::getUserByBaknameFromDb(const std::string &bakname) {
    try {
        typedef odb::query<User> Query;
        return User::ptr(_db.query_one<User>(Query::bakname == bakname));
    } catch (const odb::exception &e) {
        ERR("数据库通过备用名获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 7. 通过状态&身份获取用户信息列表(注：需定义视图结构)
StatusIdentifyUserList::ptr UserData::getIdentifyUserListFromDb(
    const UserStatus status, const IdentifyType identify,
    const size_t page, const size_t size) {
    StatusIdentifyUserList::ptr list = std::make_shared<StatusIdentifyUserList>();
    try {
        // 分页获取指定身份、状态的用户列表
        std::string limit = ASC_LIMIT_PAGE(page, size);
        typedef odb::query<StatusIdentifyUser> Query;
        typedef odb::result<StatusIdentifyUser> Result;
        Query cond;
        if (status == UserStatus::UNKNOWN)
            cond = Query(Query::UserIdentifyRole::identify_type == identify);
        else
            cond = Query(Query::User::status == status && Query::UserIdentifyRole::identify_type == identify);
        Result res(_db.query<StatusIdentifyUser>(cond + limit));
        for (auto &item : res) {
            list->users.push_back(item);
        }
        // 分页获取指定身份、状态的用户总量
        typedef odb::query<StatusIdentifyUserCount> CountQuery;
        if (status == UserStatus::UNKNOWN)
            cond = Query(CountQuery::UserIdentifyRole::identify_type == identify);
        else
            cond = Query(CountQuery::User::status == status && CountQuery::UserIdentifyRole::identify_type == identify);
        auto count = _db.query_one<StatusIdentifyUserCount>(cond);
        if (count)
            list->total = count->count;
        return list;
    } catch (const odb::exception &e) {
        ERR("数据库通过状态&身份获取用户信息列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 10. 修改数据库用户信息
void UserData::updateToDb(const User::ptr &user) {
    // 传入对象必须是从数据库查询到的持久化对象
    try {
        _db.update(*user);
    } catch (const odb::exception &e) {
        ERR("数据库更新用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
// 11. 向缓存添加用户信息
void UserData::insertToCache(const User::ptr &user) {
    try {
        std::string key = getCacheKey(user->user_id());
        std::unordered_map<std::string, std::string> user_data;
        user_data[_key_user_id] = user->user_id();
        user_data[_key_email] = user->email();
        user_data[_key_nickname] = user->nickname();
        user_data[_key_status] = std::to_string((int)user->status());
        if (user->phone())
            user_data[_key_phone] = user->phone().get();
        if (user->bakname())
            user_data[_key_bak_nickname] = user->bakname().get();
        if (user->avatar())
            user_data[_key_avatar] = user->avatar().get();
        if (user->remark())
            user_data[_key_remark] = user->remark().get();
        user_data[_key_reg_time] = boost::posix_time::to_simple_string(user->reg_time());
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        redis.hmset(key, user_data.begin(), user_data.end());
        redis.expire(key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));

    } catch (const sw::redis::Error &e) {
        ERR("缓存添加用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    } catch (const std::exception &e) {
        ERR("缓存添加用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 12. 从缓存获取用户信息
User::ptr UserData::getUserFromCache(const std::string &uid) {
    std::unordered_map<std::string, std::string> user_data;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(uid);
        redis.hgetall(key, std::inserter(user_data, user_data.end()));
        if (user_data.empty())
            return nullptr;

        User::ptr user = std::make_shared<User>();
        user->set_user_id(user_data[_key_user_id]);
        user->set_email(user_data[_key_email]);
        user->set_nickname(user_data[_key_nickname]);
        user->set_status((UserStatus)std::stoi(user_data[_key_status]));
        if (!user_data[_key_phone].empty())
            user->set_phone(user_data[_key_phone]);
        if (!user_data[_key_bak_nickname].empty())
            user->set_bakname(user_data[_key_bak_nickname]);
        if (!user_data[_key_avatar].empty())
            user->set_avatar(user_data[_key_avatar]);
        if (!user_data[_key_remark].empty())
            user->set_remark(user_data[_key_remark]);
        user->set_reg_time(boost::posix_time::time_from_string(user_data[_key_reg_time]));
        return user;
    } catch (const sw::redis::Error &e) {
        ERR("缓存获取用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    } catch (const std::exception &e) {
        ERR("解析缓存用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 13. 从缓存删除用户信息
void UserData::removeFromCache(const std::string &uid) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(uid);
        redis.del(key);
    } catch (const sw::redis::Error &e) {
        ERR("缓存删除用户信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
// 14. 获取缓存key
std::string UserData::getCacheKey(const std::string &uid) const {
    return _cache_prefix + uid;
}

} // namespace vp_data
