#include "svc_mq.h"

namespace svc_transcode {

TranscodeMq::TranscodeMq(const SvcData::ptr &svc_data,
                         const std::string &access_url,
                         const std::string &temp_path,
                         const ms_scaff::hls::HlsTranscoder::ptr &transcoder,
                         ms_scaff::mq::MQClient::ptr &mq_client,
                         const ms_scaff::mq::declare_settings &declare_settings)
    : _access_url(access_url),
      _temp_path(temp_path),
      _svc_data(svc_data),
      _transcoder(transcoder),
      _subscriber(ms_scaff::mq::MQFactory::create<ms_scaff::mq::Subscriber>(mq_client, declare_settings)),
      _worker(std::make_shared<SvcWorker>()) {
    _subscriber->consume(std::bind(&TranscodeMq::callback, this, std::placeholders::_1, std::placeholders::_2));
}

void TranscodeMq::callback(const char *data, size_t len) {
    DBG("收到视频转码请求");
    // 解析消息
    api_message::HLSTranscodeMsg msg;
    bool ret = msg.ParseFromArray(data, len);
    if (!ret) {
        ERR("解析视频转码消息失败");
        return;
    }

    for (int i = 0; i < msg.video_id_size(); i++) {
        try {
            auto task = std::bind(&TranscodeMq::transcode, this, msg.video_id(i));
            _worker->addTask(task);
            DBG("提交视频转码任务成功: {}", msg.video_id(i));
        } catch (const vp_error::VpException &e) {
            ERR("提交视频转码任务失败: {}", e.what());
        } catch (const std::exception &e) {
            ERR("提交视频转码任务失败: {}", e.what());
        }
    }
}

void TranscodeMq::transcode(std::string video_id) {
    std::string video_src_local_path, m3u8_path;
    std::vector<std::string> old_ts_paths;
    auto cleanup = [&]() {
        if (!video_src_local_path.empty()) std::remove(video_src_local_path.c_str());
        if (!m3u8_path.empty()) std::remove(m3u8_path.c_str());
        for (auto &old_ts_path : old_ts_paths) {
            std::remove(old_ts_path.c_str());
        }
    };
    try {
        // 1. 根据视频id，获取视频元信息，提取视频文件id
        auto video_meta = _svc_data->getVideoMeta(video_id);
        std::string video_file_id = video_meta->video_fid();
        // 2. 根据视频文件id，获取视频文件元信息，提取视频文件路径
        auto video_file_meta = _svc_data->getVideoFile(video_file_id);
        std::string video_src_remote_path = video_file_meta->path();
        // 3. 根据文件存储路径, 从fdfs中下载文件数据到本地临时文件路径
        video_src_local_path = _temp_path + "/" + video_file_id;
        bool ret = ms_scaff::fdfs::FDFSClient::download_to_file(video_src_remote_path, video_src_local_path);
        if (!ret) {
            ERR("下载视频文件失败: {} - {} - {} - {}", video_id, video_file_id, video_src_remote_path, video_src_local_path);
            throw vp_error::VpException(vp_error::VpError::TRANSCODE_FAILED);
        }
        // 4. 调用hls转码器，对视频文件进行转码，生成m3u8文件和ts文件
        m3u8_path = _temp_path + "/" + video_file_id + ".m3u8";
        ret = _transcoder->transcode(video_src_local_path, m3u8_path);
        if (!ret) {
            ERR("视频转码失败: {} - {} ", video_src_local_path, m3u8_path);
            throw vp_error::VpException(vp_error::VpError::TRANSCODE_FAILED);
        }
        // 5. 解析m3u8文件，获取分片信息
        ms_scaff::hls::M3U8Info m3u8_info(m3u8_path);
        if (!m3u8_info.parse()) {
            ERR("解析m3u8文件失败: {}", m3u8_path);
            throw vp_error::VpException(vp_error::VpError::TRANSCODE_FAILED);
        }

        auto &pieces = m3u8_info.pieces();
        for (auto &piece : pieces) {
            std::string ts_local_path = _temp_path + "/" + piece.second;
            old_ts_paths.push_back(ts_local_path);
        }
        for (auto &piece : pieces) {
            // 6. 将ts文件上传到fdfs中,并一一获取文件存储路径，用于更新m3u8文件中的分片路径
            std::string ts_local_path = _temp_path + "/" + piece.second;
            auto ts_remote_path = ms_scaff::fdfs::FDFSClient::upload_from_file(ts_local_path);
            if (!ts_remote_path) {
                ERR("上传ts文件失败: {}", ts_local_path);
                throw vp_error::VpException(vp_error::VpError::TRANSCODE_FAILED);
            }

            // 将ts文件元信息新增到数据库中
            vp_data::File ts_file;
            const std::string ts_fid = ms_scaff::util::RANDOM::code();
            ts_file.set_file_id(ts_fid);
            ts_file.set_path(*ts_remote_path);
            ts_file.set_mime("video/mp2t");
            ts_file.set_size(std::filesystem::file_size(ts_local_path));
            ts_file.set_uploader_uid(video_meta->uploader_uid());
            piece.second = _access_url + ts_fid;
            _svc_data->newFile(ts_file);
        }
        // 7. 修改m3u8文件中的分片路径，并上传m3u8文件到fdfs中，获取对应文件存储路径
        m3u8_info.write();
        auto m3u8_remote_path = ms_scaff::fdfs::FDFSClient::upload_from_file(m3u8_path);
        if (!m3u8_remote_path) {
            ERR("上传m3u8文件失败: {}", m3u8_path);
            throw vp_error::VpException(vp_error::VpError::TRANSCODE_FAILED);
        }
        // 8. 将m3u8文件存储路径更新到视频元信息中，并修改文件mime信息
        video_file_meta->set_path(*m3u8_remote_path);
        video_file_meta->set_mime("application/x-mpegURL");
        _svc_data->setFile(video_file_meta);
        // 9. 更新视频元信息，修改转码状态：转码中 -> 待审核
        video_meta->set_status(vp_data::VideoStatus::AUDITING);
        _svc_data->setVideo(video_meta);
        // 10. 删除fdfs中转码前的视频文件
        ms_scaff::fdfs::FDFSClient::remove(video_src_remote_path);
    } catch (...) {
        // 异常路径同样需要清理本地临时文件，清理后交由callback按视频粒度处理
        cleanup();
        throw;
    }
    // 11. 删除本地临时文件
    cleanup();
}

} // namespace svc_transcode