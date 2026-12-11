#include "svc_data.h"

namespace svc_transcode {

SvcData::SvcData(const ms_scaff::odb::mysql_settings &ms) : _mql(ms_scaff::odb::DBFactory::mysql(ms)) {}

vp_data::Video::ptr SvcData::getVideoMeta(const std::string &video_id) {
    try {
        odb::transaction mtx(_mql->begin());
        // 1. 通过视频ID,获取视频元信息
        vp_data::VideoDBData vd(mtx);
        auto video = vd.get(video_id);
        mtx.commit();
        return video;
    } catch (const vp_error::VpException &e) {
        ERR("获取视频元信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取视频元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
vp_data::File::ptr SvcData::getVideoFile(const std::string &video_fid) {
    try {
        odb::transaction mtx(_mql->begin());
        // 1. 通过视频ID,获取视频元信息
        vp_data::FileData fd(mtx);
        auto fileInfo = fd.selectById(video_fid);
        if (!fileInfo) {
            throw vp_error::VpException(vp_error::VpError::FILE_NOT_FOUND);
        }
        mtx.commit();
        return fileInfo;
    } catch (const vp_error::VpException &e) {
        ERR("获取视频文件信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取视频文件信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::setVideo(vp_data::Video::ptr &video) {
    try {
        odb::transaction mtx(_mql->begin());
        vp_data::VideoDBData vd(mtx);
        vd.set(video);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("设置视频元信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("设置视频元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::setFile(vp_data::File::ptr &file) {
    try {
        odb::transaction mtx(_mql->begin());
        vp_data::FileData fd(mtx);
        fd.update(*file);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("设置视频文件信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("设置视频文件信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

void SvcData::newFile(vp_data::File &file) {
    try {
        odb::transaction mtx(_mql->begin());
        vp_data::FileData fd(mtx);
        fd.insert(file);
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("新增视频文件信息失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("新增视频文件信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

} // namespace svc_transcode