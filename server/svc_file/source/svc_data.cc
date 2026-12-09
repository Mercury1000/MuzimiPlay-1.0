#include "svc_data.h"
#include <common/error.h>
#include <microservice_scaffold/odb.h>

namespace svc_file {

SvcData::SvcData(const ms_scaff::odb::mysql_settings &ms, const ms_scaff::redis::redis_settings &rs, ms_scaff::mq::MQClient::ptr &mq_client, const ms_scaff::mq::declare_settings &settings)
    : _mql(ms_scaff::odb::DBFactory::mysql(ms)),
      _redis(ms_scaff::redis::RedisFactory::create(rs)),
      _cache_sync(std::make_shared<CacheDelete>(mq_client, *_redis, settings)) {}

SvcData::~SvcData() = default;

std::optional<std::string> SvcData::getSessionUser(const std::string &session_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData session_tbl(mtx, rtx, _cache_sync);
        auto session = session_tbl.selectBySid(session_id);
        if (session) {
            return *session->user_id();
        }
    } catch (const vp_error::VpException &e) {
        ERR("获取会话用户失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取会话用户失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
    return std::nullopt;
}

bool SvcData::newFileMeta(vp_data::File &file) {
    try {
        odb::transaction mtx(_mql->begin());
        vp_data::FileData file_tbl(mtx);
        file_tbl.insert(file);
        mtx.commit();
        return true;
    } catch (const vp_error::VpException &e) {
        ERR("新增文件元信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("新增文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

bool SvcData::removeFileMeta(const std::string &file_id) {
    try {
        odb::transaction mtx(_mql->begin());
        vp_data::FileData file_tbl(mtx);
        file_tbl.remove(file_id);
        mtx.commit();
        return true;
    } catch (const vp_error::VpException &e) {
        ERR("删除文件元信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("删除文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

vp_data::File::ptr SvcData::getFileMeta(const std::string &file_id) {
    try {
        odb::transaction mtx(_mql->begin());
        vp_data::FileData file_tbl(mtx);
        return file_tbl.selectById(file_id);
    } catch (const vp_error::VpException &e) {
        ERR("获取文件元信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

} // namespace svc_file
