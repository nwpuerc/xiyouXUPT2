cmake_minimum_required(VERSION 3.10)
project(BeautySDK VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 选项
option(BUILD_SHARED_LIBS "Build shared library" ON)
option(BUILD_EXAMPLES "Build example programs" ON)
option(BUILD_TESTS "Build tests" OFF)
option(ENABLE_NEON "Enable ARM NEON optimizations" OFF)
option(ENABLE_OPENMP "Enable OpenMP parallelization" OFF)

# 设置输出目录
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 源文件
set(SDK_SOURCES
    src/beauty_sdk.cpp
)

# 头文件
set(SDK_HEADERS
    include/beauty_sdk.h
)

# 创建库
add_library(beauty_sdk ${SDK_SOURCES} ${SDK_HEADERS})

# 包含目录
target_include_directories(beauty_sdk PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# 编译定义
target_compile_definitions(beauty_sdk PRIVATE BEAUTY_SDK_EXPORTS)

# 平台特定设置
if(WIN32)
    target_compile_definitions(beauty_sdk PRIVATE _CRT_SECURE_NO_WARNINGS)
elseif(APPLE)
    # macOS/iOS 特定设置
    set_target_properties(beauty_sdk PROPERTIES
        FRAMEWORK FALSE
        MACOSX_RPATH TRUE
    )
elseif(ANDROID)
    # Android 特定设置
    target_link_libraries(beauty_sdk log)
    if(ENABLE_NEON)
        target_compile_options(beauty_sdk PRIVATE -mfpu=neon -mfloat-abi=softfp)
    endif()
elseif(UNIX)
    # Linux 特定设置
    if(ENABLE_NEON)
        target_compile_options(beauty_sdk PRIVATE -mfpu=neon)
    endif()
endif()

# OpenMP 支持
if(ENABLE_OPENMP)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(beauty_sdk PRIVATE OpenMP::OpenMP_CXX)
        target_compile_options(beauty_sdk PRIVATE ${OpenMP_CXX_FLAGS})
    endif()
endif()

# 示例程序
if(BUILD_EXAMPLES)
    add_executable(beauty_example examples/simple_example.cpp)
    target_link_libraries(beauty_example PRIVATE beauty_sdk)
    
    add_executable(beauty_demo examples/demo_app.cpp)
    target_link_libraries(beauty_demo PRIVATE beauty_sdk)
endif()

# 测试
if(BUILD_TESTS)
    enable_testing()
    add_executable(beauty_test tests/test_beauty.cpp)
    target_link_libraries(beauty_test PRIVATE beauty_sdk)
    add_test(NAME BeautyTest COMMAND beauty_test)
endif()

# 安装规则
include(GNUInstallDirs)

install(TARGETS beauty_sdk
    EXPORT BeautySDKTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES ${SDK_HEADERS}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 导出配置
install(EXPORT BeautySDKTargets
    FILE BeautySDKTargets.cmake
    NAMESPACE BeautySDK::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BeautySDK
)

# 生成配置文件
include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/BeautySDKConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/BeautySDKConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BeautySDK
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/BeautySDKConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/BeautySDKConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/BeautySDKConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BeautySDK
)

# 打印配置信息
message(STATUS "")
message(STATUS "Beauty SDK Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Shared library: ${BUILD_SHARED_LIBS}")
message(STATUS "  Examples: ${BUILD_EXAMPLES}")
message(STATUS "  Tests: ${BUILD_TESTS}")
message(STATUS "  NEON optimization: ${ENABLE_NEON}")
message(STATUS "  OpenMP: ${ENABLE_OPENMP}")
message(STATUS "")
