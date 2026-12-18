#include "error.h"

namespace vp_error {
std::string vp_error_to_string(VpError error) {
    switch (error) {
    case VpError::SUCCESS:
        return "操作成功";
    case VpError::INVALID_SESSION:
        return "无效会话";
    case VpError::UPLOAD_TO_FDFS_FAILED:
        return "上传文件到FDFS失败";
    case VpError::DATABASE_OP_FAILED:
        return "数据库操作失败";
    case VpError::REDIS_OP_FAILED:
        return "Redis操作失败";
    case VpError::FILE_NOT_FOUND:
        return "文件不存在";
    case VpError::DOWNLOAD_FROM_FDFS_FAILED:
        return "从FDFS下载文件失败";
    case VpError::MQ_OP_FAILED:
        return "MQ操作失败";
    case VpError::USER_NOT_FOUND:
        return "用户不存在";
    case VpError::SESSION_INVALID:
        return "会话无效";
    case VpError::VERIFY_CODE_INVALID:
        return "验证码无效";
    case VpError::SERVER_ERROR:
        return "服务器错误";
    case VpError::SESSION_ALREADY_LOGIN:
        return "会话已登录";
    case VpError::SESSION_NOT_LOGIN:
        return "会话未登录";
    case VpError::USER_STATISTIC_NOT_FOUND:
        return "用户统计信息不存在";
    case VpError::USER_IDENTIFY_ROLE_NOT_FOUND:
        return "用户身份角色不存在";
    case VpError::USER_ALREADY_FOLLOWED:
        return "用户已关注该用户";
    case VpError::USER_NOT_FOLLOWED:
        return "用户未关注该用户";
    case VpError::PERMISSION_DENIED:
        return "权限不足";
    case VpError::USER_PASSWORD_OR_USERNAME_ERROR:
        return "用户名或密码错误";
    case VpError::MAIL_CODE_ERROR:
        return "邮件验证码错误";
    case VpError::USER_ALREADY_HAS_ADMIN_ROLE:
        return "用户已存在管理员身份角色";
    case VpError::USER_NOT_ADMIN:
        return "用户不是管理员";
    case VpError::INVALID_FILE_DATA:
        return "无效的文件数据";
    case VpError::DATA_ERROR:
        return "数据异常";
    case VpError::INVALID_CACHE_KEY:
        return "无效的缓存键";
    case VpError::ELASTIC_OP_FAILED:
        return "ElasticSearch操作失败";
    case VpError::VIDEO_NOT_FOUND:
        return "视频不存在";
    case VpError::TRANSCODE_FAILED:
        return "视频转码失败";
    case VpError::SERVICE_NOT_FOUND:
        return "服务未找到";
    case VpError::RPC_REQUEST_FAILED:
        return "RPC请求失败";
    case VpError::CLIENT_REQUEST_PARAM_INVALID:
        return "客户端请求参数无效";
    }
    return "未知错误";
}

VpException::VpException(VpError error) : _error(error), _msg(vp_error_to_string(error)) {}

const char *VpException::what() const noexcept {
    return _msg.c_str();
}

const int VpException::code() const noexcept {
    return static_cast<int>(_error);
}

VpError VpException::error() const noexcept {
    return _error;
}
} // namespace vp_error
