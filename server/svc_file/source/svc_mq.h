#pragma once
#include "svc_data.h"
#include <cstddef>
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/fdfs.h>

namespace svc_file {

class FileRemoveMq {
    public:
    using ptr = std::shared_ptr<FileRemoveMq>;
    FileRemoveMq(const SvcData::ptr &svc_data, ms_scaff::mq::MQClient::ptr &mq_client, const ms_scaff::mq::declare_settings &declare_settings);
    ~FileRemoveMq();

    private:
    // 处理文件删除消息队列消息的回调函数：根据消息内容删除文件元信息并删除文件
    void callback(const char *data, size_t len);
    // 删除子文件
    void remove_subfile(const std::string &path);

    private:
    // 业务层数据操作对象：获取/新增/删除文件元信息
    SvcData::ptr _svc_data;
    // 消息队列订阅者 ：订阅文件删除消息队列并处理消息
    ms_scaff::mq::Subscriber::ptr _subscriber;
};

} // namespace svc_file