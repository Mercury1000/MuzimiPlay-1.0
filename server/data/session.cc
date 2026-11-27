#include "session.h"
#include <common/error.h>
#include "message.pb.h"

namespace vp_data {
const std::string SessionData::_cache_prefix = "_vp_session_";
const int SessionData::_cache_expire = 3600;
const std::string SessionData::_field_session_id = "sessionId";
const std::string SessionData::_field_user_id = "userId";
SessionData::SessionData(odb::transaction &mtx, sw::redis::Transaction &rtx, CacheSync::ptr cache_sync)
    : _mtx(mtx), _rtx(rtx), _db(_mtx.database()), _redis(_rtx.redis()), _cache_sync(cache_sync) {}

void SessionData::insert(Session &session) {
    try {
        insertToDb(session);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void SessionData::update(Session &session) {
    try {
        // session可能是从缓存获取的，但update的对象必须是从数据库中获取的持久对象
        auto ss = selectFromDb(session.session_id());
        if (!ss) {
            insertToDb(session);
            return;
        }
        ss->set_user_id(session.user_id());
        updateToDb(*ss);
        _cache_sync->syncCache({getCacheKey(session.session_id())});
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void SessionData::removeBySid(const std::string &session_id) {
    try {
        removeBySidFromDb(session_id);
        _cache_sync->syncCache({getCacheKey(session_id)});
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void SessionData::removeByUid(const std::string &user_id) {
    try {
        // 1.从数据库通过用户ID获取会话列表
        auto list = selectFromDbByUid(user_id);
        if (list.empty())
            return;

        // 2.删除所有会话缓存
        std::vector<std::string> session_ids;
        for (const auto &session : list) {
            DBG("删除用户 {} 原有会话：{}", user_id, session->session_id());
            removeFromRedis(session->session_id());
            session_ids.push_back(session->session_id());
        }
        // 3.发布删除消息
        publishDeleteMessage(session_ids);
        // 4.删除数据库会话
        removeByUidFromDb(user_id);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

Session::ptr SessionData::selectBySid(const std::string &session_id) {
    try {
        // 1.优先从缓存获取
        auto session = selectFromRedis(session_id);
        if (session)
            return session;

        // 2.缓存未命中则从数据库获取，并添加缓存
        session = selectFromDb(session_id);
        if (session) {
            insertToRedis(*session);
        }
        return session;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

std::string SessionData::getCacheKey(const std::string &session_id) const {
    return _cache_prefix + session_id;
}
void SessionData::insertToDb(Session &session) {
    try {
        _db.persist(session);
    } catch (const odb::exception &e) {
        ERR("向数据库新增会话信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void SessionData::updateToDb(Session &session) {
    try {
        _db.update(session);
    } catch (const odb::exception &e) {
        ERR("更新数据库会话信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void SessionData::removeBySidFromDb(const std::string &session_id) {
    try {
        typedef odb::query<Session> Query;
        _db.erase_query<Session>(Query::session_id == session_id);
    } catch (const odb::exception &e) {
        ERR("通过会话ID删除数据库会话失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void SessionData::removeByUidFromDb(const std::string &user_id) {
    try {
        typedef odb::query<Session> Query;
        _db.erase_query<Session>(Query::user_id == user_id);
    } catch (const odb::exception &e) {
        ERR("通过用户ID删除数据库会话失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
Session::ptr SessionData::selectFromDb(const std::string &session_id) {
    try {
        typedef odb::query<Session> Query;
        return Session::ptr(_db.query_one<Session>(Query::session_id == session_id));
    } catch (const odb::exception &e) {
        ERR("从数据库获取会话信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
std::vector<Session::ptr> SessionData::selectFromDbByUid(const std::string &user_id) {
    try {
        typedef odb::query<SessionPtr> Query;
        odb::result result(_db.query<SessionPtr>(Query::user_id == user_id));
        std::vector<Session::ptr> sessions;
        for (const auto &i : result) {
            sessions.push_back(i.session);
        }
        return sessions;
    } catch (const odb::exception &e) {
        ERR("从数据库通过用户ID获取会话列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void SessionData::insertToRedis(Session &session) {
    try {
        std::string key = getCacheKey(session.session_id());
        std::unordered_map<std::string, std::string> data;
        data[_field_session_id] = session.session_id();
        if (session.user_id()) {
            data[_field_user_id] = session.user_id().get();
        }
        _redis.hmset(key, data.begin(), data.end());
        _redis.expire(key, std::chrono::seconds(_cache_expire));
    } catch (const sw::redis::Error &e) {
        ERR("向redis添加会话缓存失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
void SessionData::removeFromRedis(const std::string &session_id) {
    try {
        std::string key = getCacheKey(session_id);
        _redis.del(key);
    } catch (const sw::redis::Error &e) {
        ERR("通过会话ID删除缓存会话失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
Session::ptr SessionData::selectFromRedis(const std::string &session_id) {
    try {
        std::string key = getCacheKey(session_id);
        std::unordered_map<std::string, std::string> data;
        _redis.hgetall(key, std::inserter(data, data.end()));

        if (data.empty()) {
            return nullptr;
        }

        Session::ptr session = std::make_shared<Session>();
        if (data.find(_field_session_id) != data.end()) {
            session->set_session_id(data[_field_session_id]);
        }
        if (data.find(_field_user_id) != data.end()) {
            session->set_user_id(data[_field_user_id]);
        }
        return session;
    } catch (const sw::redis::Error &e) {
        ERR("从redis获取会话缓存失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}

void SessionData::publishDeleteMessage(const std::vector<std::string> &session_ids) {
    // 1.构造消息
    api_message::DeleteCacheMsg msg;
    std::vector<std::string> keys;
    for (const auto &session_id : session_ids) {
        std::string key = getCacheKey(session_id);
        msg.add_key(key);
        keys.push_back(key);
    }
    // 2.发布消息
    _cache_sync->syncCache(keys);
}
} // namespace vp_data
