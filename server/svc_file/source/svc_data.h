#pragma once
#include "svc_sync.h"
#include <file.h>
#include <optional>
#include <session.h>

namespace svc_file {
class SvcData {
    public:
    using ptr = std::shared_ptr<SvcData>;
    SvcData(const ms_scaff::odb::mysql_settings &ms, const ms_scaff::redis::redis_settings &rs, ms_scaff::mq::MQClient::ptr &mq_client, const ms_scaff::mq::declare_settings &settings);
    std::optional<std::string> getSessionUser(const std::string &session_id);
    bool newFileMeta(vp_data::File &file);
    bool removeFileMeta(const std::string &file_id);
    vp_data::File::ptr getFileMeta(const std::string &file_id);
    ~SvcData();

    private:
    std::shared_ptr<odb::database> _mql;
    std::shared_ptr<sw::redis::Redis> _redis;
    CacheDelete::ptr _cache_sync;
};
} // namespace svc_file