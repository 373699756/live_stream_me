# 海思 himix200 交叉编译工具链
# 使用方法:
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/himix200.cmake
# 可选覆盖:
#   -DCROSS_PREFIX=/path/to/bin/arm-himix200-linux-
#   -DZLMEDIAKIT_ROOT=/path/to/ZLMediaKit
#   -DOPENSSL_ROOT=/path/to/openssl/install
#   -DZLIB_ROOT=/path/to/zlib/install
#   -DLIBSRTP_ROOT=/path/to/libsrtp/install
#   -DUSRSCTP_ROOT=/path/to/usrsctp/install
#   -DCMAKE_SYSROOT=/path/to/sysroot

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

# 避免 try_compile 在交叉编译阶段尝试运行目标程序。
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# 工具链前缀，支持外部覆盖。
set(CROSS_PREFIX "arm-himix200-linux-" CACHE STRING "Cross compiler prefix")

# 查找 ZLMediaKit 源码根目录，支持外部覆盖。
get_filename_component(_ZLMEDIAKIT_ROOT_DEFAULT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(ZLMEDIAKIT_ROOT "${_ZLMEDIAKIT_ROOT_DEFAULT}" CACHE PATH "ZLMediaKit source root")

# 依赖安装根目录，支持外部覆盖。
set(OPENSSL_ROOT "${ZLMEDIAKIT_ROOT}/openssl-1.1.1w/install" CACHE PATH "OpenSSL install root")
set(ZLIB_ROOT "${ZLMEDIAKIT_ROOT}/zlib-1.3.1/install" CACHE PATH "zlib install root")
set(LIBSRTP_ROOT "${ZLMEDIAKIT_ROOT}/libsrtp-2.3.0/install" CACHE PATH "libsrtp install root")
set(USRSCTP_ROOT "${ZLMEDIAKIT_ROOT}/usrsctp-git/install" CACHE PATH "usrsctp install root")

# 编译器与二进制工具。
set(CMAKE_C_COMPILER "${CROSS_PREFIX}gcc" CACHE FILEPATH "C compiler" FORCE)
set(CMAKE_CXX_COMPILER "${CROSS_PREFIX}g++" CACHE FILEPATH "C++ compiler" FORCE)
set(CMAKE_AR "${CROSS_PREFIX}ar" CACHE FILEPATH "Archive manager" FORCE)
set(CMAKE_RANLIB "${CROSS_PREFIX}ranlib" CACHE FILEPATH "Ranlib" FORCE)
set(CMAKE_STRIP "${CROSS_PREFIX}strip" CACHE FILEPATH "Strip" FORCE)
set(CMAKE_OBJCOPY "${CROSS_PREFIX}objcopy" CACHE FILEPATH "Objcopy" FORCE)
set(CMAKE_NM "${CROSS_PREFIX}nm" CACHE FILEPATH "Nm" FORCE)
set(CMAKE_LINKER "${CROSS_PREFIX}ld" CACHE FILEPATH "Linker" FORCE)

# 如果外部显式提供了 sysroot，则将其纳入查找根。
set(_HIMIX200_FIND_ROOTS
    "${OPENSSL_ROOT}"
    "${ZLIB_ROOT}"
    "${LIBSRTP_ROOT}"
    "${USRSCTP_ROOT}")
if(CMAKE_SYSROOT)
  list(PREPEND _HIMIX200_FIND_ROOTS "${CMAKE_SYSROOT}")
endif()

list(REMOVE_DUPLICATES _HIMIX200_FIND_ROOTS)

# 约束 find_package/find_library/find_path 优先走目标根目录。
set(CMAKE_FIND_ROOT_PATH "${_HIMIX200_FIND_ROOTS}" CACHE STRING "Cross find root path" FORCE)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# 为 find_* 提供明确候选路径，减少误命中宿主机库。
list(APPEND CMAKE_PREFIX_PATH
  "${OPENSSL_ROOT}"
  "${ZLIB_ROOT}"
  "${LIBSRTP_ROOT}"
  "${USRSCTP_ROOT}")

list(APPEND CMAKE_LIBRARY_PATH
  "${OPENSSL_ROOT}/lib"
  "${ZLIB_ROOT}/lib"
  "${LIBSRTP_ROOT}/lib"
  "${USRSCTP_ROOT}/lib")

list(APPEND CMAKE_INCLUDE_PATH
  "${OPENSSL_ROOT}/include"
  "${ZLIB_ROOT}/include"
  "${LIBSRTP_ROOT}/include"
  "${USRSCTP_ROOT}/include")

# 给常见 find_package 模块明确根目录提示。
set(OPENSSL_ROOT_DIR "${OPENSSL_ROOT}" CACHE PATH "OpenSSL root dir" FORCE)
set(ENV{OPENSSL_ROOT_DIR} "${OPENSSL_ROOT}")
set(PKG_CONFIG_USE_CMAKE_PREFIX_PATH ON CACHE BOOL "Use CMAKE_PREFIX_PATH for pkg-config" FORCE)

# 交叉编译专用变量。
set(CROSS_COMPILE TRUE CACHE BOOL "Cross compiling" FORCE)

get_property(_HIMIX200_BANNER_PRINTED GLOBAL PROPERTY HIMIX200_BANNER_PRINTED)
if(NOT _HIMIX200_BANNER_PRINTED)
  message(STATUS "========================================")
  message(STATUS " 海思 himix200 交叉编译工具链")
  message(STATUS "========================================")
  message(STATUS "CROSS_PREFIX:    ${CROSS_PREFIX}")
  message(STATUS "CMAKE_SYSROOT:   ${CMAKE_SYSROOT}")
  message(STATUS "ZLMediaKit_ROOT: ${ZLMEDIAKIT_ROOT}")
  message(STATUS "OPENSSL_ROOT:    ${OPENSSL_ROOT}")
  message(STATUS "ZLIB_ROOT:       ${ZLIB_ROOT}")
  message(STATUS "LIBSRTP_ROOT:    ${LIBSRTP_ROOT}")
  message(STATUS "USRSCTP_ROOT:    ${USRSCTP_ROOT}")
  message(STATUS "FIND_ROOT_PATH:  ${CMAKE_FIND_ROOT_PATH}")
  message(STATUS "========================================")
  set_property(GLOBAL PROPERTY HIMIX200_BANNER_PRINTED TRUE)
endif()
