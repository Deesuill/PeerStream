cmake_minimum_required(VERSION 3.22)

project(PeerStream 
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    Network
    Multimedia
)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(PeerStream
    src/main.cpp

    src/network/NetworkManager.h
    src/network/NetworkManager.cpp

    src/network/Protocol.h
    src/network/Protocol.cpp

    src/video/ImageCodec.h
    src/video/ImageCodec.cpp

    src/video/ImageProvider.h
    src/video/ImageProvider.cpp
    
    src/video/CameraManager.h
    src/video/CameraManager.cpp

    src/video/StreamManager.h
    src/video/StreamManager.cpp

    src/video/FrameProcessor.h
    src/video/FrameProcessor.cpp
)

qt_add_qml_module(PeerStream
    URI PeerStream
    VERSION 1.0
    QML_FILES
        src/ui/Main.qml

        src/ui/ConnectionPanel.qml
        src/ui/MultimediaPanel.qml

        src/ui/CameraPanel.qml
        src/ui/ImagePanel.qml

        src/ui/StreamPanel.qml
        src/ui/StreamStatistics.qml
        
        src/ui/ChatPanel.qml
        src/ui/ChatMessage.qml
)

target_link_libraries(PeerStream PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Network
    Qt6::Multimedia
)

if(ANDROID)
    set_target_properties(PeerStream PROPERTIES
        QT_ANDROID_PACKAGE_NAME
            "com.peerstream.app"

        QT_ANDROID_MIN_SDK_VERSION
            28

        QT_ANDROID_TARGET_SDK_VERSION
            35

        QT_ANDROID_VERSION_CODE
            1

        QT_ANDROID_VERSION_NAME
            "0.1.0"
    )
endif()