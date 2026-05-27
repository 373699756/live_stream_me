#!/bin/bash
# ZLMediaKit 流媒体服务器编译脚本
# 用于海思himix200交叉编译

set -e

# 路径配置
ZLMAKE_ROOT="/home/cp/Public/hisi/ZLMediaKit"
TOOLCHAIN_PREFIX="arm-himix200v002-linux-"

# 交叉编译工具
CC="${TOOLCHAIN_PREFIX}g++"
STRIP="${TOOLCHAIN_PREFIX}strip"

# 头文件和库路径
INCLUDE_PATH="${ZLMAKE_ROOT}/install/include"
LIB_PATH="${ZLMAKE_ROOT}/install/lib"
ZLTOOLKIT_PATH="${ZLMAKE_ROOT}/build/3rdpart/ZLToolKit/lib"

# 输出目录
OUTPUT_DIR="./output"
mkdir -p ${OUTPUT_DIR}

# 编译
echo "编译 media_server..."
${CC} -o ${OUTPUT_DIR}/media_server media_server.cpp \
    -I${INCLUDE_PATH} \
    -L${LIB_PATH} \
    -L${ZLTOOLKIT_PATH} \
    -Wl,-rpath,${LIB_PATH} \
    -Wl,-rpath,${ZLTOOLKIT_PATH} \
    -lmk_api \
    -lzlmediakit \
    -lZLToolKit \
    -lssl \
    -lcrypto \
    -lsrtp2 \
    -lusrsctp \
    -lpthread \
    -lrt \
    -lm \
    -std=c++11 \
    -O2

# 剥离调试信息
${STRIP} ${OUTPUT_DIR}/media_server

echo ""
echo "编译完成: ${OUTPUT_DIR}/media_server"
ls -la ${OUTPUT_DIR}/media_server

# 复制依赖库到输出目录
echo ""
echo "复制依赖库..."
mkdir -p ${OUTPUT_DIR}/lib
cp ${LIB_PATH}/*.so* ${OUTPUT_DIR}/lib/ 2>/dev/null || true
cp ${ZLTOOLKIT_PATH}/*.so* ${OUTPUT_DIR}/lib/ 2>/dev/null || true

# 复制配置文件
echo ""
echo "复制配置文件..."
cp ${ZLMAKE_ROOT}/conf/config.ini ${OUTPUT_DIR}/

# 创建必要目录
mkdir -p ${OUTPUT_DIR}/logs
mkdir -p ${OUTPUT_DIR}/hls

# 复制www目录 (Web管理界面)
cp -r ${ZLMAKE_ROOT}/www ${OUTPUT_DIR}/
cp -r ${ZLMAKE_ROOT}/conf ${OUTPUT_DIR}/

echo ""
echo "=========================================="
echo " 部署到目标板:"
echo "=========================================="
echo "  scp -r ${OUTPUT_DIR}/* root@目标板IP:/opt/media_server/"
echo ""
echo " 目标板上运行:"
echo "  cd /opt/media_server"
echo "  ./media_server"
echo ""
echo "=========================================="
