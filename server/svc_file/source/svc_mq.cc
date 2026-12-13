#include <message.pb.h>
#include "svc_mq.h"
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/util.h>
#include <microservice_scaffold/hls.h>
#include <filesystem>

namespace svc_file {

FileRemoveMq::FileRemoveMq(const SvcData::ptr &svc_data,
                           ms_scaff::mq::MQClient::ptr &mq_client,
                           const ms_scaff::mq::declare_settings &declare_settings)
    : _svc_data(svc_data), _subscriber(ms_scaff::mq::MQFactory::create<ms_scaff::mq::Subscriber>(mq_client, declare_settings)) {
    _subscriber->consume(std::bind(&FileRemoveMq::callback, this, std::placeholders::_1, std::placeholders::_2));
}

FileRemoveMq::~FileRemoveMq() = default;

void FileRemoveMq::callback(const char *data, size_t len) {
    api_message::DeleteFileMsg msg;
    bool ret = msg.ParseFromArray(data, len);
    if (!ret) {
        ERR("解析文件删除消息失败");
        return;
    }
    // 遍历文件ID
    // 1.获取文件元信息中的文件路径
    // 2.根据文件路径通过fdfs删除文件
    // 3.删除文件元信息
    for (int i = 0; i < msg.file_id_size(); i++) {
        try {
            auto file = _svc_data->getFileMeta(msg.file_id(i));
            if (!file) {
                ERR("文件{}元信息不存在", msg.file_id(i));
                continue;
            }
            auto path = file->path();
            // 先删除子文件
            remove_subfile(path);
            ms_scaff::fdfs::FDFSClient::remove(path);
            _svc_data->removeFileMeta(msg.file_id(i));
            INF("文件删除成功:{}-{}", msg.file_id(i), path);
        } catch (const vp_error::VpException &e) {
            ERR("删除文件{}失败: {}", msg.file_id(i), e.what());
        } catch (const std::exception &e) {
            ERR("删除文件{}失败: {}", msg.file_id(i), e.what());
        }
    }
}

void FileRemoveMq::remove_subfile(const std::string &path) {
    // 1. 判断文件后缀是否为m3u8,不是则直接返回
    try {
        std::string ext = std::filesystem::path(path).extension();
        if (ext != ".m3u8") {
            return;
        }
        DBG("删除文件格式为m3u8, 先删除分片文件: {}", path);
        // 2. 下载文件到本地，解析m3u8文件，获取分片信息
        std::string temp_path = "./" + ms_scaff::util::RANDOM::code();
        bool ret = ms_scaff::fdfs::FDFSClient::download_to_file(path, temp_path);
        if (!ret) {
            ERR("下载m3u8文件失败: {}", path);
            throw vp_error::VpException(vp_error::VpError::DOWNLOAD_FROM_FDFS_FAILED);
        }
        ms_scaff::hls::M3U8Info m3u8_info(temp_path);
        if (!m3u8_info.parse()) {
            ERR("解析m3u8文件失败: {}", path);
            std::remove(temp_path.c_str());
            return;
        }
        // 3. 遍历分片信息，删除ts文件
        auto &pieces = m3u8_info.pieces();
        for (auto &piece : pieces) {
            // 1. 解析获取文件ID
            std::string url = piece.second;
            std::string file_id = url.substr(url.find_last_of("/") + 1);
            DBG("删除子文件: {}", file_id);
            // 2. 通过文件ID，获取文件元信息，提取文件存储路径
            auto file_meta = _svc_data->getFileMeta(file_id);
            if (!file_meta) {
                ERR("文件元信息不存在: {}", file_id);
                continue;
            }
            std::string file_remote_path = file_meta->path();
            // 3. 根据文件存储路径, 从fdfs中删除文件
            bool ret = ms_scaff::fdfs::FDFSClient::remove(file_remote_path);
            if (!ret) {
                ERR("从fdfs删除子文件失败: {}", file_remote_path);
                continue;
            }
            // 4. 删除文件元信息
            _svc_data->removeFileMeta(file_id);
        }
        // 4. 删除本地临时文件
        std::remove(temp_path.c_str());
    } catch (const vp_error::VpException &e) {
        ERR("删除子文件失败: {}", e.what());
    } catch (const std::exception &e) {
        ERR("删除子文件失败: {}", e.what());
    }
}

} // namespace svc_file