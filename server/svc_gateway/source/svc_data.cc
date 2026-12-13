#include "svc_data.h"

namespace svc_gateway {
SvcData::SvcData(const ms_scaff::odb::mysql_settings &ms, const ms_scaff::redis::redis_settings &rs)
    : _mql(ms_scaff::odb::DBFactory::mysql(ms)), _redis(ms_scaff::redis::RedisFactory::create(rs)) {}

void SvcData::judgePermission(const std::string &session_id, const std::string &url) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 先通过url获取授权角色信息,如果操作不需要授权,则返回true
        vp_data::PermissionRoleData prd(mtx, rtx);
        auto roles = prd.list(url);
        if (roles.count(vp_data::RoleType::UNKNOWN)) return;

        // 通过会话ID获取用户ID
        vp_data::SessionData sd(mtx, rtx);
        auto ss = sd.selectBySid(session_id);
        if (ss == nullptr) {
            ERR("会话不存在:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        std::vector<vp_data::RoleType> user_roles;
        if (!ss->user_id()) {
            user_roles.push_back(vp_data::RoleType::USER_GUEST);
        } else {
            // 通过用户ID获取用户身份角色信息
            vp_data::UserIdentifyRoleData urd(mtx, rtx);
            for (auto &user_identify_role : urd.list(ss->user_id().get())) {
                user_roles.push_back(user_identify_role.role_type());
            }
        }
        mtx.commit();

        // 检查用户角色是否包含授权角色
        for (auto role : user_roles) {
            if (roles.count(role)) {
                return;
            }
        }
        WRN("用户操作权限不足：{}-{}", ss->user_id().get(), url);
        throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
    } catch (const vp_error::VpException &e) {
        ERR("操作请求失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("操作请求失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
} // namespace svc_gateway
