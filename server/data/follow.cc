#include "follow.h"
#include <common/error.h>

namespace vp_data {
FollowData::FollowData(odb::transaction &mtx) : _mtx(mtx), _db(_mtx.database()) {
}
void FollowData::insert(const std::string &follower_uid, const std::string &followed_uid) {
    try {
        insertToDb(follower_uid, followed_uid);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void FollowData::remove(const std::string &follower_uid, const std::string &followed_uid) {
    try {
        removeFromDb(follower_uid, followed_uid);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
bool FollowData::judge(const std::string &follower_uid, const std::string &followed_uid) {
    try {
        return judgeFromDb(follower_uid, followed_uid);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void FollowData::insertToDb(const std::string &follower_uid, const std::string &followed_uid) {
    try {
        Follow follow(follower_uid, followed_uid);
        _db.persist(follow);
    } catch (const odb::exception &e) {
        ERR("新增关注关系到数据库失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void FollowData::removeFromDb(const std::string &follower_uid, const std::string &followed_uid) {
    try {
        typedef odb::query<Follow> Query;
        _db.erase_query<Follow>(Query::follower_uid == follower_uid && Query::followed_uid == followed_uid);
    } catch (const odb::exception &e) {
        ERR("删除关注关系到数据库失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
bool FollowData::judgeFromDb(const std::string &follower_uid, const std::string &followed_uid) {
    try {
        typedef odb::query<Follow> Query;
        return _db.query_one<Follow>(Query::follower_uid == follower_uid && Query::followed_uid == followed_uid) != nullptr;
    } catch (const odb::exception &e) {
        ERR("判断关注关系是否存在到数据库失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

} // namespace vp_data
