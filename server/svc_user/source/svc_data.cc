#include "svc_data.h"
#include <microservice_scaffold/util.h>
#include <common/error.h>

namespace svc_user {

SvcData::SvcData(const ms_scaff::odb::mysql_settings &ms,
                 const ms_scaff::redis::redis_settings &rs,
                 ms_scaff::mq::MQClient::ptr &mq_client,
                 const ms_scaff::mq::declare_settings &settings)
    : _mql(ms_scaff::odb::DBFactory::mysql(ms)),
      _redis(ms_scaff::redis::RedisFactory::create(rs)),
      _cache_sync(std::make_shared<CacheDelete>(mq_client, *_redis, settings)) {}

// 临时登录：生成会话id，向数据库新增临时会话信息
std::string SvcData::tempLogin() {
    std::string ssid = ms_scaff::util::RANDOM::code();
    vp_data::Session ss(ssid);
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        sd.insert(ss);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
    return ssid;
}
// 会话登录：获取会话信息，返回是否是临时会话
bool SvcData::SessionLogin(const std::string &session_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto ss = sd.selectBySid(session_id);
        if (ss == nullptr) {
            ERR("会话不存在:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        mtx.commit();
        if (!ss->user_id())
            return true;

        return false;
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 获取验证码：生成验证码和验证码id，向缓存新增验证码信息,返回验证码id和验证码
void SvcData::getVerifyCode(const std::string &session_id, std::string &codeId, std::string &code) {
    codeId = ms_scaff::util::RANDOM::code();
    code = ms_scaff::util::RANDOM::code(_code_len, ms_scaff::util::UUID_TYPE::NUM);
    try {
        auto rtx = _redis->transaction(false, false);
        vp_data::VerifyCodeData vcd(rtx);
        vcd.insert(codeId, session_id, code);
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

// 登录或注册：
void SvcData::loginOrRegister(const std::string &ssid, const std::string &cid, const std::string &code, const std::string &email) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 获取验证码信息，进行比对
        vp_data::VerifyCodeData vcd(rtx);
        auto vcode = vcd.get(cid);
        if (vcode == nullptr || vcode->code != code || vcode->session_id != ssid) {
            vcd.remove(cid);
            ERR("验证码错误:{}", code);
            throw vp_error::VpException(vp_error::VpError::VERIFY_CODE_INVALID);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        // 判断email是否注册
        bool ret = ud.isExist(email);
        if (!ret) {
            // 未注册-新增用户
            std::string uid = ms_scaff::util::RANDOM::code();
            ud.insert(uid, email);
            // 新增用户身份角色
            vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
            uird.insert(uid, vp_data::IdentifyType::NORMAL, vp_data::RoleType::USER_NORNAL);
            // 更新会话信息
            vp_data::Session ss(ssid, uid);
            sd.update(ss);
        } else {
            // 已注册
            // 获取会话信息，判断会话是否登录，已登录则报错
            auto ss = sd.selectBySid(ssid);
            if (ss == nullptr) {
                ERR("未找到会话信息:{}", ssid);
                throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
            }
            if (ss->user_id()) {
                WRN("会话已登录:{}-{}", ssid, ss->user_id().get());
                throw vp_error::VpException(vp_error::VpError::SESSION_ALREADY_LOGIN);
            }
            // 通过email获取用户信息，更新会话信息
            auto user = ud.getUserByEmail(email);
            if (user == nullptr) {
                ERR("无法通过该邮箱找到用户:{}", email);
                throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
            }
            // 删除该用户的旧会话信息(不支持同一用户多会话)
            sd.removeByUid(user->user_id());
            // 更新会话信息
            ss->set_user_id(user->user_id());
            sd.update(*ss);
        }

        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 密码登录：通过用户名获取用户信息，比对密码，更新会话信息
void SvcData::passwordLogin(const std::string &session_id, const std::string &username, const std::string &password) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        auto user = ud.verify(username, password);
        if (user == nullptr) {
            WRN("用户名或密码错误:{}", username);
            throw vp_error::VpException(vp_error::VpError::USER_PASSWORD_OR_USERNAME_ERROR);
        }
        // 更新会话信息
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        // 删除该用户的旧会话信息(不支持同一用户多会话)
        sd.removeByUid(user->user_id());
        vp_data::Session ss(session_id, user->user_id());
        sd.update(ss);
        mtx.commit();

    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 注销：更新会话信息，返回临时会话id
std::string SvcData::logout(const std::string &session_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        vp_data::Session ss(session_id);
        sd.update(ss);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
    return session_id;
}
// 修改昵称：获取会话信息，更新昵称
void SvcData::setNickname(const std::string &session_id, const std::string &nickname) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        ud.updateNickname(session->user_id().get(), nickname);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 修改密码：获取会话信息，更新密码
void SvcData::setPassword(const std::string &session_id, const std::string &password) {
    try {
        if (password.empty()) {
            WRN("密码为空:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::CLIENT_REQUEST_PARAM_INVALID);
        }
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        ud.updatePasswd(session->user_id().get(), password);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 修改头像：获取会话信息，更新头像
std::optional<std::string> SvcData::setAvatar(const std::string &session_id, const std::string &avatarId) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        auto old_avatar = ud.updateAvatar(session->user_id().get(), avatarId);
        mtx.commit();
        return old_avatar;
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 修改状态：获取会话信息；获取会话用户身份角色，获取目标用户的身份角色，更新目标用户的状态
void SvcData::setStatus(const std::string &session_id, const std::string &target_uid, vp_data::UserStatus status) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        // 判断操作权限
        std::string cur_uid = session->user_id().get();
        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        if (uird.hasRole(cur_uid, vp_data::RoleType::ADMIN_NORMAL) && uird.hasRole(target_uid, vp_data::RoleType::ADMIN_SUPER)) {
            ERR("普管无法操作超管用户:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        if (cur_uid == target_uid) {
            ERR("无法修改自身状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        ud.updateStatus(target_uid, status);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 获取用户详细信息：获取会话信息，返回用户详细信息
vp_data::UserDetail::ptr SvcData::getUserDetail(const std::string &session_id, const std::optional<const std::string> uid) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        // 获取当前用户详细信息
        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();
        std::string dst_uid;
        if (!uid) {
            dst_uid = cur_uid;
        } else {
            // 获取目标用户详细信息
            dst_uid = *uid;
        }

        auto user_detail = std::make_shared<vp_data::UserDetail>();
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        auto user = ud.getUser(dst_uid);
        if (user == nullptr) {
            ERR("用户不存在:{}", dst_uid);
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        }
        vp_data::UserStatisticData usd(mtx, rtx);
        auto user_statistic = usd.getStatistic(dst_uid);
        if (user_statistic == nullptr) {
            ERR("用户统计信息不存在:{}", dst_uid);
            throw vp_error::VpException(vp_error::VpError::USER_STATISTIC_NOT_FOUND);
        }
        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        auto identify_roles = uird.list(dst_uid);
        if (identify_roles.empty()) {
            ERR("用户身份角色不存在:{}", dst_uid);
            throw vp_error::VpException(vp_error::VpError::USER_IDENTIFY_ROLE_NOT_FOUND);
        }
        user_detail->user = user;
        user_detail->statistic = user_statistic;
        user_detail->identify_roles = identify_roles;
        vp_data::FollowData fd(mtx);
        user_detail->isFollowed = fd.judge(cur_uid, dst_uid);

        mtx.commit();
        return user_detail;
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 新增关注：获取会话信息，新增关注关系
void SvcData::newFollow(const std::string &session_id, const std::string &uid) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::FollowData fd(mtx);
        if (fd.judge(cur_uid, uid)) {
            ERR("用户已关注该用户:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::USER_ALREADY_FOLLOWED);
        }

        fd.insert(cur_uid, uid);
        // 更新缓存中当前用户关注数量，以及目标用户粉丝数量
        vp_data::UserStatisticData usd(mtx, rtx);
        usd.updateFollowedCount(cur_uid, 1);
        usd.updateFollowerCount(uid, 1);

        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 取消关注：获取会话信息，删除关注关系
void SvcData::delFollow(const std::string &session_id, const std::string &uid) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::FollowData fd(mtx);
        if (!fd.judge(cur_uid, uid)) {
            ERR("用户未关注该用户:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOLLOWED);
        }

        fd.remove(cur_uid, uid);
        // 更新缓存中当前用户关注数量，以及目标用户粉丝数量
        vp_data::UserStatisticData usd(mtx, rtx);
        usd.updateFollowedCount(cur_uid, -1);
        usd.updateFollowerCount(uid, -1);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 新增管理员：获取会话信息，获取会话用户身份角色，新增管理员身份角色
void SvcData::newAdmin(const std::string &session_id, const api_message::AdminInfo &info) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        if (uird.hasRole(cur_uid, vp_data::RoleType::ADMIN_NORMAL) && info.roletype() == (int)vp_data::RoleType::ADMIN_SUPER) {
            ERR("普管无法新增超管用户:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        // 判断目标用户邮箱是否已注册普通用户，若未注册，则新增普通用户身份角色
        if (!ud.isExist(info.email())) {
            std::string uid = ms_scaff::util::RANDOM::code();
            ud.insert(uid, info.email());
            ud.updateAdmin(uid, info.nickname(), info.usermemo(), (vp_data::UserStatus)info.userstatus());
            uird.insert(uid, vp_data::IdentifyType::NORMAL, vp_data::RoleType::USER_NORNAL);
            uird.insert(uid, vp_data::IdentifyType::ADMIN, (vp_data::RoleType)info.roletype());
        } else {
            auto user = ud.getUserByEmail(info.email());
            if (uird.hasIdentify(user->user_id(), vp_data::IdentifyType::ADMIN)) {
                ERR("用户已存在管理员身份角色:{}", user->user_id());
                throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
            }
            uird.insert(user->user_id(), vp_data::IdentifyType::ADMIN, (vp_data::RoleType)info.roletype());
            ud.updateAdmin(user->user_id(), info.nickname(), info.usermemo(), (vp_data::UserStatus)info.userstatus());
        }

        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 编辑管理员：获取会话信息，获取会话用户身份角色，获取目标用户的身份角色，更新目标用户的身份角色
void SvcData::setAdmin(const std::string &session_id, const api_message::AdminInfo &info) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        if (uird.hasRole(cur_uid, vp_data::RoleType::ADMIN_NORMAL) && uird.hasRole(info.userid(), vp_data::RoleType::ADMIN_SUPER)) {
            ERR("普管无法编辑超管用户:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        if (cur_uid == info.userid() && info.userstatus() == (int)vp_data::UserStatus::DISABLE) {
            ERR("当前用户无法禁用自己:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        ud.updateAdmin(info.userid(), info.nickname(), info.usermemo(), (vp_data::UserStatus)info.userstatus());
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 删除管理员：获取会话信息，获取会话用户身份角色，获取目标用户的身份角色，删除目标用户的身份角色
void SvcData::delAdmin(const std::string &session_id, const std::string &uid) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        if (uird.hasRole(cur_uid, vp_data::RoleType::ADMIN_NORMAL) && uird.hasRole(uid, vp_data::RoleType::ADMIN_SUPER)) {
            ERR("普管无法删除超管用户:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        uird.remove(uid, vp_data::IdentifyType::ADMIN);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
// 获取管理员列表：获取会话信息，返回管理员列表
vp_data::StatusIdentifyUserList::ptr SvcData::getAdminList(const std::string &session_id, vp_data::UserStatus status, int page, int size) {
    vp_data::StatusIdentifyUserList::ptr result;
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        result = ud.getIdentifyUserList(status, vp_data::IdentifyType::ADMIN, page, size);
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
    return result;
}
// 通过邮箱获取指定管理员信息
vp_data::StatusIdentifyUser::ptr SvcData::getAdmin(const std::string &session_id, const std::string &email) {
    vp_data::StatusIdentifyUser::ptr result;
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);

        vp_data::SessionData sd(mtx, rtx, _cache_sync);
        auto session = sd.selectBySid(session_id);
        if (session == nullptr) {
            ERR("未找到会话信息:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!session->user_id()) {
            WRN("会话未登录:{}", session_id);
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        std::string cur_uid = session->user_id().get();

        vp_data::UserIdentifyRoleData uird(mtx, rtx, _cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        result = std::make_shared<vp_data::StatusIdentifyUser>();
        result->user = ud.getUserByEmail(email);
        if (result->user == nullptr) {
            ERR("未找到管理员信息:{}", email);
            throw vp_error::VpException(vp_error::VpError::USER_NOT_FOUND);
        }
        if (!uird.hasIdentify(result->user->user_id(), vp_data::IdentifyType::ADMIN)) {
            ERR("用户不是管理员:{}", result->user->user_id());
            throw vp_error::VpException(vp_error::VpError::USER_NOT_ADMIN);
        }
        const std::string uid = result->user->user_id();
        if (uird.hasRole(uid, vp_data::RoleType::ADMIN_NORMAL)) {
            result->role_type = vp_data::RoleType::ADMIN_NORMAL;
        } else {
            result->role_type = vp_data::RoleType::ADMIN_SUPER;
        }
    } catch (const vp_error::VpException &e) {
        throw;
    } catch (const std::exception &e) {
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
    return result;
}

} // namespace svc_user
