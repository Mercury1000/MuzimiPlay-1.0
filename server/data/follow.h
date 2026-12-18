#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {
class FollowData {
    public:
    using ptr = std::shared_ptr<FollowData>;
    FollowData(odb::transaction &mtx);
    void insert(const std::string &follower_uid, const std::string &followed_uid);
    void remove(const std::string &follower_uid, const std::string &followed_uid);
    bool judge(const std::string &follower_uid, const std::string &followed_uid);

    private:
    // 1. 向数据库新增关注关系
    void insertToDb(const std::string &follower_uid, const std::string &followed_uid);
    // 2. 从数据库删除关注关系
    void removeFromDb(const std::string &follower_uid, const std::string &followed_uid);
    // 3. 从数据库判断关注关系是否存在
    bool judgeFromDb(const std::string &follower_uid, const std::string &followed_uid);

    private:
    odb::transaction &_mtx;
    odb::database &_db;
};
} // namespace vp_data
