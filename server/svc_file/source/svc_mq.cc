#include <message.pb.h>
#include "svc_mq.h"
#include <microservice_scaffold/mq.h>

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

} // namespace svc_file