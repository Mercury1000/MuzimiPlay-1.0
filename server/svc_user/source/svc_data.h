#pragma once
#include <user.h>
#include <session.h>
#include <follow.h>
#include <user_identify_role.h>
#include <user_statistic.h>
#include <permission_role.h>
#include <verify_code.h>
#include <base.pb.h>
#include <user.pb.h>
#include <message.pb.h>
#include <optional>
#include "svc_sync.h"
#include "data.h"
#include "data-odb.hxx"

namespace svc_user {
class SvcData {
    public:
    using ptr = std::shared_ptr<SvcData>;
    SvcData(const ms_scaff::odb::mysql_settings &ms,
            const ms_scaff::redis::redis_settings &rs,
            ms_scaff::mq::MQClient::ptr &mq_client,
            const ms_scaff::mq::declare_settings &settings);

    // 临时登录：生成会话id，向数据库新增临时会话信息
    std::string tempLogin();
    // 会话登录：获取会话信息，返回是否是临时会话
    bool SessionLogin(const std::string &session_id);
    // 获取验证码：生成验证码和验证码id，向缓存新增验证码信息,返回验证码id和验证码
    void getVerifyCode(const std::string &session_id, std::string &codeId, std::string &code);
    // 登录或注册：获取验证码信息，进行比对； 判断email是否注册。未注册-新增用户，更新会话信息，已注册-更新会话信息
    void loginOrRegister(const std::string &ssid, const std::string &cid, const std::string &code, const std::string &email);
    // 密码登录：通过用户名获取用户信息，比对密码，更新会话信息
    void passwordLogin(const std::string &session_id, const std::string &username, const std::string &password);
    // 注销：更新会话信息，返回临时会话id
    std::string logout(const std::string &session_id);
    // 修改昵称：获取会话信息，更新昵称
    void setNickname(const std::string &session_id, const std::string &nickname);
    // 修改密码：获取会话信息，更新密码
    void setPassword(const std::string &session_id, const std::string &password);
    // 修改头像：获取会话信息，更新头像
    std::optional<std::string> setAvatar(const std::string &session_id, const std::string &avatarId);
    // 修改状态：获取会话信息；获取会话用户身份角色，获取目标用户的身份角色，更新目标用户的状态
    void setStatus(const std::string &session_id, const std::string &target_uid, vp_data::UserStatus status);
    // 获取用户详细信息：获取会话信息，返回用户详细信息
    vp_data::UserDetail::ptr getUserDetail(const std::string &session_id, const std::optional<const std::string> uid = std::nullopt);
    // 新增关注：获取会话信息，新增关注关系
    void newFollow(const std::string &session_id, const std::string &uid);
    // 取消关注：获取会话信息，删除关注关系
    void delFollow(const std::string &session_id, const std::string &uid);
    // 新增管理员：获取会话信息，获取会话用户身份角色，新增管理员身份角色
    void newAdmin(const std::string &session_id, const api_message::AdminInfo &info);
    // 编辑管理员：获取会话信息，获取会话用户身份角色，获取目标用户的身份角色，更新目标用户的身份角色
    void setAdmin(const std::string &session_id, const api_message::AdminInfo &info);
    // 删除管理员：获取会话信息，获取会话用户身份角色，获取目标用户的身份角色，删除目标用户的身份角色
    void delAdmin(const std::string &session_id, const std::string &uid);
    // 获取管理员列表：获取会话信息，返回管理员列表
    vp_data::StatusIdentifyUserList::ptr getAdminList(const std::string &session_id, vp_data::UserStatus status, int page, int size);
    // 通过邮箱获取指定管理员信息
    vp_data::StatusIdentifyUser::ptr getAdmin(const std::string &session_id, const std::string &email);

    private:
    const size_t _code_len = 6;
    std::shared_ptr<odb::database> _mql;
    std::shared_ptr<sw::redis::Redis> _redis;
    CacheDelete::ptr _cache_sync;
};
} // namespace svc_user
