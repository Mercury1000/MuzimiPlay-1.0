cmake_minimum_required(VERSION 3.19)
project(MuzimiPlay LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt6 REQUIRED COMPONENTS Network) #添加网络模块

qt_standard_project_setup()

# qt_standard_project_setup() 只默认开启 AUTOMOC 和 AUTOUIC，不含 AUTORCC，
# 不显式开启的话 .qrc 资源文件会被忽略，启动页图片无法加载
set(CMAKE_AUTORCC ON)

qt_add_executable(MuzimiPlay
    WIN32 MACOSX_BUNDLE
    main.cpp

    imageRrc.qrc
    startuppage.h startuppage.cpp
    muzimiplayer.h
    muzimiplayer.cpp
    muzimiplayer.ui
    pageswitchbutton.h pageswitchbutton.cpp
    util.h
    uimotion.h
    homepagewidget.h homepagewidget.cpp homepagewidget.ui
    searchlineedit.h searchlineedit.cpp
    videobox.h videobox.cpp videobox.ui
    ripplepushbutton.h
    ripplepushbutton.cpp
    playerpage.h playerpage.cpp playerpage.ui
    playslider.h playslider.cpp playslider.ui
    volume.h volume.cpp volume.ui
    playspeed.h playspeed.cpp playspeed.ui
    barrageedit.h barrageedit.cpp
    myselfwidget.h myselfwidget.cpp myselfwidget.ui
    avatarbutton.h avatarbutton.cpp
    modifymyselfdialog.h modifymyselfdialog.cpp modifymyselfdialog.ui
    newpassworddialog.h newpassworddialog.cpp newpassworddialog.ui
    uploadvideopage.h uploadvideopage.cpp uploadvideopage.ui
    adminwidget.h adminwidget.cpp adminwidget.ui
    checktable.h checktable.cpp checktable.ui
    roletable.h roletable.cpp roletable.ui
    checktableitem.h checktableitem.cpp checktableitem.ui
    roletableitem.h roletableitem.cpp roletableitem.ui
    edituserdialog.h edituserdialog.cpp edituserdialog.ui
    pagebutton.h pagebutton.cpp
    paginator.h paginator.cpp
    login.h login.cpp login.ui
    toast.h toast.cpp
    mpv/client.h mpv/render.h mpv/render_gl.h mpv/stream_cb.h
    mpv/mpvplayer.cpp mpv/mpvplayer.h
    bulletscreenitem.h bulletscreenitem.cpp
    loadingspinner.h loadingspinner.cpp
    model/datacenter.h model/datacenter.cpp
    model/data.h model/data.cpp
    netclient/netclient.h netclient/netclient.cpp
    test/TestHttp.h
    images/PlayPage/cancelLike.png
    images/homePage/turnBack.png
    confirmdialog.h confirmdialog.cpp
    MuzimiPlay.rc
)
include_directories(${PROJECT_SOURCE_DIR})

target_link_libraries(MuzimiPlay
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt6::Network
)

set(MPV_DLL ${CMAKE_CURRENT_SOURCE_DIR}/mpv/dll/libmpv-2.dll) #设置mpv库目录
target_link_libraries(MuzimiPlay PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${MPV_DLL})

install(TARGETS MuzimiPlay
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

#把服务器配置文件复制到exe所在目录，程序运行时从该目录读取
add_custom_command(TARGET MuzimiPlay POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/config.ini
        $<TARGET_FILE_DIR:MuzimiPlay>/config.ini
)

qt_generate_deploy_app_script(
    TARGET MuzimiPlay
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
