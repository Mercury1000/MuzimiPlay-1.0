#pragma once
#include <string>

namespace vp_error {
enum class VpError {
    SUCCESS = 0,
    INVALID_SESSION,
    UPLOAD_TO_FDFS_FAILED,
    DATABASE_OP_FAILED,
    FILE_NOT_FOUND,
    DOWNLOAD_FROM_FDFS_FAILED
};

inline std::string vp_error_to_string(VpError error) {
    switch (error) {
    case VpError::SUCCESS:
        return "操作成功";
    case VpError::INVALID_SESSION:
        return "无效会话";
    case VpError::UPLOAD_TO_FDFS_FAILED:
        return "上传文件到FDFS失败";
    case VpError::DATABASE_OP_FAILED:
        return "数据库操作失败";
    case VpError::FILE_NOT_FOUND:
        return "文件不存在";
    case VpError::DOWNLOAD_FROM_FDFS_FAILED:
        return "从FDFS下载文件失败";
    }
    return "未知错误";
}

class VpException : public std::exception {
    public:
    VpException(VpError error) : _error(error), _msg(vp_error_to_string(error)) {}
    inline const char *what() const noexcept override {
        return _msg.c_str();
    }
    inline const int code() const noexcept {
        return static_cast<int>(_error);
    }

    private:
    VpError _error;
    std::string _msg;
};

} // namespace vp_error
