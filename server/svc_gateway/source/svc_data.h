#pragma once
#include <permission_role.h>
#include <user_identify_role.h>
#include <session.h>
#include "data-odb.hxx"
#include <common/error.h>

namespace svc_gateway {

class SvcData {
    public:
    using ptr = std::shared_ptr<SvcData>;
    SvcData(const ms_scaff::odb::mysql_settings &ms, const ms_scaff::redis::redis_settings &rs);
    void judgePermission(const std::string &session_id, const std::string &url);

    private:
    std::shared_ptr<odb::database> _mql;
    std::shared_ptr<sw::redis::Redis> _redis;
};

} // namespace svc_gateway