#include "svc_data.h"
#include "cathe_sync.h"
#include <microservice_scaffold/odb.h>
#include <optional>

namespace svc_file {

SvcData::SvcData(const ms_scaff::odb::mysql_settings &ms, const ms_scaff::redis::redis_settings &rs, ms_scaff::mq::MQClient::ptr &mq_client)
    : _mql(ms_scaff::odb::DBFactory::mysql(ms)), _redis(ms_scaff::redis::RedisFactory::create(rs)), _cathe_sync(vp_data::CatheSyncFactory::create(mq_client, *_redis)) {}

SvcData::~SvcData() = default;

std::optional<std::string> SvcData::getSessionUser(const std::string &session_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto &db = mtx.database();
        auto rtx = _redis->transaction(false, false);
        auto r = rtx.redis();
        vp_data::SessionData session_tbl(db, r, _cathe_sync);
        auto session = session_tbl.selectBySid(session_id);
        if (session) {
            return *session->user_id();
        }
    } catch (odb::exception &e) {
        ERR("获取会话用户失败: {}", e.what());
        return std::nullopt;
    }
    return std::nullopt;
}

bool SvcData::newFileMeta(vp_data::File &file) {
    try {
        odb::transaction mtx(_mql->begin());
        auto &db = mtx.database();
        vp_data::FileData file_tbl(db);
        file_tbl.insert(file);
        mtx.commit();
        return true;
    } catch (odb::exception &e) {
        ERR("新增文件元信息失败: {}", e.what());
        return false;
    }
}

bool SvcData::removeFileMeta(const std::string &file_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto &db = mtx.database();
        vp_data::FileData file_tbl(db);
        file_tbl.remove(file_id);
        mtx.commit();
        return true;
    } catch (odb::exception &e) {
        ERR("删除文件元信息失败: {}", e.what());
        return false;
    }
}

vp_data::File::ptr SvcData::getFileMeta(const std::string &file_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto &db = mtx.database();
        vp_data::FileData file_tbl(db);
        return file_tbl.selectById(file_id);
    } catch (odb::exception &e) {
        ERR("获取文件元信息失败: {}", e.what());
        return nullptr;
    }
}

} // namespace svc_file