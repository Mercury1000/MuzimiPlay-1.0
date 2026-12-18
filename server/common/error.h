#pragma once
#include <exception>
#include <string>

namespace vp_error {
enum class VpError {
    SUCCESS = 0,
    INVALID_SESSION,
    UPLOAD_TO_FDFS_FAILED,
    DATABASE_OP_FAILED,
    REDIS_OP_FAILED,
    FILE_NOT_FOUND,
    DOWNLOAD_FROM_FDFS_FAILED,
    MQ_OP_FAILED,
    USER_NOT_FOUND,
    USER_STATISTIC_NOT_FOUND,
    USER_IDENTIFY_ROLE_NOT_FOUND,
    SESSION_INVALID,
    SESSION_ALREADY_LOGIN,
    SESSION_NOT_LOGIN,
    SERVER_ERROR,
    VERIFY_CODE_INVALID,
    USER_NOT_ADMIN,
    USER_PASSWORD_OR_USERNAME_ERROR,
    PERMISSION_DENIED,
    USER_ALREADY_FOLLOWED,
    USER_NOT_FOLLOWED,
    MAIL_CODE_ERROR,
    USER_ALREADY_HAS_ADMIN_ROLE,
    INVALID_FILE_DATA,
    DATA_ERROR,
    INVALID_CACHE_KEY,
    ELASTIC_OP_FAILED,
    VIDEO_NOT_FOUND,
    TRANSCODE_FAILED,
    SERVICE_NOT_FOUND,
    RPC_REQUEST_FAILED,
    CLIENT_REQUEST_PARAM_INVALID
};

std::string vp_error_to_string(VpError error);

class VpException : public std::exception {
    public:
    VpException(VpError error);
    const char *what() const noexcept override;
    const int code() const noexcept;
    VpError error() const noexcept;

    private:
    VpError _error;
    std::string _msg;
};

} // namespace vp_error
