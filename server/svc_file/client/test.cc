#include <microservice_scaffold/rpc.h>
#include <microservice_scaffold/etcd.h>
#include <microservice_scaffold/log.h>
#include <microservice_scaffold/mq.h>
#include <gflags/gflags.h>
#include <microservice_scaffold/util.h>

#include <base.pb.h>
#include <file.pb.h>
#include <message.pb.h>
#include <common/error.h>

DEFINE_string(mq_url, "amqp://admin:123456@192.168.77.151:5672/", "消息队列地址");
DEFINE_string(reg_center_addr, "http://192.168.77.151:2379", "服务注册中心地址");
DEFINE_string(svc_name, "file", "服务名称");
DEFINE_string(delete_queue_info,
              R"({"exchange":"delete_file_exchange",
                "type":"direct","queue":"delete_file_queue",
                "binding_key":"delete_file_key",
                "delayed_ttl":0})",
              "Json格式的文件删除消息队列信息");

int main(int argc, char **argv) {
    gflags::ParseCommandLineFlags(&argc, &argv, true);
    // 1. 初始化日志系统
    ms_scaff::log::log_init();
    // 2. 创建MQClient对象
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(FLAGS_mq_url);
    // 3. 创建Publisher对象
    auto delete_queue_info = ms_scaff::util::JSON::deserialize(FLAGS_delete_queue_info);
    if (!delete_queue_info) {
        ERR("无效Json格式");
        return -1;
    }

    std::string svc_name = FLAGS_svc_name;
    ms_scaff::mq::declare_settings dsettings = {
        .exchange_type = (*delete_queue_info)["type"].asString(),
        .exchange = (*delete_queue_info)["exchange"].asString(),
        .queue = (*delete_queue_info)["queue"].asString(),
        .binding_key = (*delete_queue_info)["binding_key"].asString(),
        .delayed_ttl = (*delete_queue_info)["delayed_ttl"].asInt(),
    };
    auto publisher = ms_scaff::mq::MQFactory::create<ms_scaff::mq::Publisher>(mq_client, dsettings);
    // 4. 创建ms_scaff::rpc::SvcChannel服务管理对象
    ms_scaff::rpc::SvcChannels svc_channels;
    svc_channels.SetWatch(FLAGS_svc_name);
    auto online = std::bind(&ms_scaff::rpc::SvcChannels::addNode, &svc_channels, std::placeholders::_1, std::placeholders::_2);
    auto offline = std::bind(&ms_scaff::rpc::SvcChannels::delNode, &svc_channels, std::placeholders::_1, std::placeholders::_2);
    // 5. 创建ms_scaff::etcd::SvcWatcher服务发现对象
    ms_scaff::etcd::SvcWatcher watcher(FLAGS_reg_center_addr, online, offline);
    watcher.watch();

    std::string image_file_id;
    std::string video_file_id;
    {
        // 1.上传图片文件
        // a.获取信道channel
        brpc::Controller *cntl = new brpc::Controller;
        cntl->set_timeout_ms(4000); // 设置超时时间
        ms_scaff::rpc::ChannelPtr channel;
        while (!channel) {
            // WRN("没有可供调用的服务！请稍后重试...");
            std::this_thread::sleep_for(std::chrono::seconds(1));
            channel = svc_channels.getNode(svc_name);
        }
        DBG("获取到服务节点");
        // b.定义假请求
        api_message::UploadImageReq request;
        request.set_requestid("requestid-1");
        request.set_sessionid("qHZF5igJEFZuWTSj0001");
        auto *fileInfo = request.mutable_fileinfo();
        fileInfo->set_filemime("image/jpeg");
        std::string file_data;
        if (!ms_scaff::util::FUTIL::read("1.jpg", file_data)) {
            ERR("读取本地图片文件 1.jpg 失败，请检查当前工作目录");
            return -1;
        }
        fileInfo->set_filedata(file_data);
        // c.向rpc服务器发送请求
        api_message::UploadImageRsp resp;
        api_message::FileService_Stub stub(channel.get());
        stub.uploadPhoto(cntl, &request, &resp, nullptr);
        if (cntl->Failed()) {
            ERR("rpc请求失败: {}", cntl->ErrorText());
            return -1;
        }
        // d.处理响应 (一个文件Id)
        if (resp.errorcode() == (int)vp_error::VpError::SUCCESS) {
            auto file_result = resp.mutable_result();
            std::cout << "上传图片Id: " << file_result->fileid() << std::endl;
            image_file_id = file_result->fileid();
        } else {
            ERR("上传图片失败: {}", resp.errormsg());
        }
    }
    // {
    //     // 2.下载图片文件
    //     // a.获取信道channel
    //     brpc::Controller *cntl = new brpc::Controller;
    //     cntl->set_timeout_ms(4000); // 设置超时时间
    //     ms_scaff::rpc::ChannelPtr channel;
    //     while (!channel) {
    //         // WRN("没有可供调用的服务！请稍后重试...");
    //         std::this_thread::sleep_for(std::chrono::seconds(1));
    //         channel = svc_channels.getNode(svc_name);
    //     }
    //     DBG("获取到服务节点");
    //     // b.定义假请求
    //     api_message::DownloadImageReq request;
    //     request.set_requestid("requestid-1");
    //     request.set_sessionid("session_id_1");
    //     request.set_fileid(image_file_id);
    //     // c.向rpc服务器发送请求
    //     api_message::DownloadImageRsp resp;
    //     api_message::FileService_Stub stub(channel.get());
    //     stub.downloadPhoto(cntl, &request, &resp, nullptr);
    //     if (cntl->Failed()) {
    //         ERR("rpc请求失败: {}", cntl->ErrorText());
    //         return -1;
    //     }
    //     // d.处理响应 (文件mime与文件数据)
    //     if (resp.errorcode() == (int)vp_error::VpError::SUCCESS) {
    //         auto file_result = resp.mutable_result();
    //         std::cout << "下载图片类型: " << file_result->filemime() << std::endl;
    //         // e.保存文件到本地
    //         ms_scaff::util::FUTIL::write("../client/2.jpg", file_result->filedata());
    //     } else {
    //         ERR("下载图片失败: {}", resp.errormsg());
    //     }
    // }
    // {
    //     // 3.上传视频文件
    //     // a.获取信道channel
    //     brpc::Controller *cntl = new brpc::Controller;
    //     cntl->set_timeout_ms(4000); // 设置超时时间
    //     ms_scaff::rpc::ChannelPtr channel;
    //     while (!channel) {
    //         // WRN("没有可供调用的服务！请稍后重试...");
    //         std::this_thread::sleep_for(std::chrono::seconds(1));
    //         channel = svc_channels.getNode(svc_name);
    //     }
    //     DBG("获取到服务节点");
    //     // b.定义假请求
    //     api_message::UploadVideoReq request;
    //     request.set_requestid("requestid-1");
    //     request.set_sessionid("session_id_1");
    //     auto *fileInfo = request.mutable_fileinfo();
    //     fileInfo->set_filemime("video/mp4");
    //     std::string file_data;
    //     ms_scaff::util::FUTIL::read("../client/1.mp4", file_data);
    //     fileInfo->set_filedata(file_data);
    //     // c.向rpc服务器发送请求
    //     api_message::UploadVideoRsp resp;
    //     api_message::FileService_Stub stub(channel.get());
    //     stub.uploadVideo(cntl, &request, &resp, nullptr);
    //     if (cntl->Failed()) {
    //         ERR("rpc请求失败: {}", cntl->ErrorText());
    //         return -1;
    //     }
    //     // d.处理响应 (一个文件Id)
    //     if (resp.errorcode() == (int)vp_error::VpError::SUCCESS) {
    //         auto file_result = resp.mutable_result();
    //         std::cout << "上传视频Id: " << file_result->fileid() << std::endl;
    //         video_file_id = file_result->fileid();
    //     } else {
    //         ERR("上传视频失败: {}", resp.errormsg());
    //     }
    // }
    // {
    //     // 4.下载视频文件
    //     // a.获取信道channel
    //     brpc::Controller *cntl = new brpc::Controller;
    //     cntl->set_timeout_ms(4000); // 设置超时时间
    //     ms_scaff::rpc::ChannelPtr channel;
    //     while (!channel) {
    //         // WRN("没有可供调用的服务！请稍后重试...");
    //         std::this_thread::sleep_for(std::chrono::seconds(1));
    //         channel = svc_channels.getNode(svc_name);
    //     }
    //     DBG("获取到服务节点");
    //     // b.定义假请求
    //     api_message::DownloadVideoReq request;
    //     request.set_requestid("requestid-1");
    //     request.set_sessionid("session_id_1");
    //     request.set_fileid(video_file_id);
    //     // c.向rpc服务器发送请求
    //     api_message::DownloadVideoRsp resp;
    //     api_message::FileService_Stub stub(channel.get());
    //     stub.downloadVideo(cntl, &request, &resp, nullptr);
    //     if (cntl->Failed()) {
    //         ERR("rpc请求失败: {}", cntl->ErrorText());
    //         return -1;
    //     }
    //     // d.处理响应 (文件mime与文件数据)
    //     if (resp.errorcode() == (int)vp_error::VpError::SUCCESS) {
    //         auto file_result = resp.mutable_result();
    //         std::cout << "下载视频类型: " << file_result->filemime() << std::endl;
    //         // e.保存文件到本地
    //         ms_scaff::util::FUTIL::write("../client/2.mp4", file_result->filedata());
    //     } else {
    //         ERR("下载视频失败: {}", resp.errormsg());
    //     }
    // }
    // {
    //     // 5.删除文件
    //     // a. 组织文件删除信息
    //     api_message::DeleteFileMsg delete_request;
    //     delete_request.add_file_id(video_file_id);
    //     delete_request.add_file_id(image_file_id);

    //     // b. 发送消息到文件删除队列
    //     publisher->publish(delete_request.SerializeAsString());
    // }

    // 退出前停止服务发现监控，取消watcher
    watcher.stop();

    return 0;
}
