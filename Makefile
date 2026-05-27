#
# @copyright: Copyright (c) 2020-2030  CETHIK SmartLighting Business Unit
#                          All Rights Reserved
# @file: Makefile
# @brief:
# @author: Chen Ping (chenping@hikresearch.com)
# @version: V1.0.0
# @date: 2020-08-07
#
#
# 修改日志:
# <table>
# <tr><th>Date       <th>Version    <th>Author        <th>Description
# <tr><td>2020-08-07 <td>V1.0.0     <td>Chen Ping     <td>重新修改下makefile，添加编译选项
# </table>
#

CROSS = arm-himix200-linux-

CPP		= @echo " g++ $@"; $(CROSS)g++
CC		= @echo " gcc $@"; $(CROSS)gcc
LD		= @echo " ld  $@"; $(CROSS)ld
AR  	= @echo " ar  $@"; $(CROSS)ar
RM		= @echo " RM  $@"; rm -f
STRIP	= @echo " strip  $@"; $(CROSS)strip


#LIB_VERSION = "$(shell svn info | grep Last | grep Rev | awk -F": " '{ print $$2 }')"
CUR_DIR = .
CUR_SRC_DIR = ./src

COMPILE_SRC = .Complie
COMPILE_PATH ?= $(COMPILE_SRC)

CFLAGS += -Wall -O2 -Os -Wunused-variable
#CFLAGS += -D_REENTRANT
#CFLAGS += -g -fstack-protector-all
#CFLAGS += -fdata-sections
#CFLAGS += -ffunction-sections
CFLAGS += -fno-aggressive-loop-optimizations -ldl -ffunction-sections -fdata-sections -O2 -Wunused-but-set-variable

# C++ specific flags
CXXFLAGS = $(CFLAGS)
CXXFLAGS += -std=c++11 -fno-rtti -fno-exceptions
LIBS_LD_CFLAGS += -fno-aggressive-loop-optimizations
#CFLAGS += -DLIB_VERSION=\"$(LIB_VERSION)\"
CFLAGS += -Dhi3516dv300
#SONY_IMX290_MIPI_2M_30FPS_12BIT	使用IMX290
#SONY_IMX327_MIPI_2M_30FPS_12BIT	使用IMX327
SENSOR0_TYPE ?= SONY_IMX290_MIPI_2M_30FPS_12BIT
SENSOR1_TYPE ?= SONY_IMX327_MIPI_2M_30FPS_12BIT


CFLAGS += -DSENSOR0_TYPE=$(SENSOR0_TYPE)
CFLAGS += -DSENSOR1_TYPE=$(SENSOR1_TYPE)		
CFLAGS += -DHI_RELEASE
CFLAGS += -DHI_XXXX
CFLAGS += -DISP_V2
CFLAGS += -DHI_ACODEC_TYPE_INNER


CFLAGS += -I$(CUR_DIR) -I$(CUR_DIR)/hisi_inc -I$(CUR_DIR)/3rdparty/include 
CFLAGS += -I$(CUR_SRC_DIR)/hisi_sample -I$(CUR_SRC_DIR)/comm 

ORTP_ENABLE ?= 0
RTMP_ENABLE ?= 0
RTSP_ENABLE ?= 0
LIVE_ENABLE ?= 0
ZLMEDIA_ENABLE ?= 1

ifeq ($(ORTP_ENABLE), 1)
CFLAGS += -DORTP_ENABLE
CFLAGS += -I$(CUR_SRC_DIR)/rtp
TARGET := ORTP_H264

LIBS += ./3rdparty/lib/libortp.a
endif

ifeq ($(RTMP_ENABLE), 1)
CFLAGS += -DRTMP_ENABLE
CFLAGS += -I$(CUR_SRC_DIR)/rtmp
TARGET := RTMP_H264

LIBS += ./3rdparty/lib/librtmp.a	#librtmp.a编译这个静态库，把z.a ssl.a crypto.a都ar进来了，所以其很大，不用依赖动态库
endif

ifeq ($(RTSP_ENABLE), 1)
CFLAGS += -DRTSP_ENABLE
CFLAGS += -I$(CUR_SRC_DIR)/rtsp_bk
TARGET := RTSP_H264
endif



ifeq ($(LIVE_ENABLE), 1)
CFLAGS += -DLIVE_ENABLE
CFLAGS += -DNO_OPENSSL
CFLAGS += -I$(CUR_SRC_DIR)/live555
CFLAGS += -I$(CUR_DIR)/3rdparty/include/live555/BasicUsageEnvironment
CFLAGS += -I$(CUR_DIR)/3rdparty/include/live555/groupsock
CFLAGS += -I$(CUR_DIR)/3rdparty/include/live555/liveMedia
CFLAGS += -I$(CUR_DIR)/3rdparty/include/live555/UsageEnvironment


TARGET := RTSP_LIVE555

LIBS += ./3rdparty/lib/libliveMedia.a		\
		./3rdparty/lib/libgroupsock.a		\
		./3rdparty/lib/libBasicUsageEnvironment.a	\
		./3rdparty/lib/libUsageEnvironment.a
endif

ifeq ($(ZLMEDIA_ENABLE), 1)
CFLAGS += -DZLMEDIA_ENABLE
CFLAGS += -I$(CUR_SRC_DIR)/zlmediakit
CFLAGS += -I$(CUR_DIR)/3rdparty/include/zlmediakit
TARGET := ZLMediaServer

# ZLMAKE_ROOT 默认路径，可通过命令行覆盖：make ZLMAKE_ROOT=/path ZLMediaServer
ZLMAKE_ROOT ?= /home/alientek/hisi/src/hisi_livestream/3rdparty/ZLMediaKit
# 头文件和库路径
#ZLMAKE_INSTALL := $(ZLMAKE_ROOT)/install
#ZLMAKE_BUILD := $(ZLMAKE_ROOT)/build
#LDFLAGS += -L$(ZLMAKE_BUILD)/3rdpart/ZLToolKit/lib
#LDFLAGS += -L$(ZLMAKE_ROOT)//release/linux/Release
#LDFLAGS += -L$(ZLMAKE_INSTALL)/lib
LDFLAGS += -L$(ZLMAKE_ROOT)/openssl-1.1.1w/install/lib
LDFLAGS += -L$(ZLMAKE_ROOT)/usrsctp-git/install/lib
LDFLAGS += -L$(ZLMAKE_ROOT)/libsrtp-2.3.0/install/lib
LDFLAGS += -L$(ZLMAKE_ROOT)/release/linux/Release
LDFLAGS += -L$(ZLMAKE_ROOT)/build/3rdpart/ZLToolKit/lib/
#LDFLAGS += -lmk_api -lzlmediakit -lZLToolKit -lssl -lcrypto -lsrtp2 -lusrsctp


# ZLMediaKit 静态库（注意顺序：依赖库在前，被依赖库在后）
# libmk_api.a 依赖 libzlmediakit.a，libzlmediakit.a 依赖 libZLToolKit.a
ZLMEDIA_LIBS += ./3rdparty/lib/libwebrtc.a \
				./3rdparty/lib/libmov.a \
				./3rdparty/lib/libjsoncpp.a \
				./3rdparty/lib/libmpeg.a \
				./3rdparty/lib/libflv.a \
				./3rdparty/lib/libext-codec.a

# ZLMediaKit 需要的动态库（ZLToolKit 用静态库，不要重复链接）
LDFLAGS += -lzlmediakit -lZLToolKit -lmk_api -lssl -lcrypto -lsrtp2 -lusrsctp

endif




IFLAGS += -g -mcpu=arm926ej-s


# LDFLAGS += 	-L$(CUR_DIR)/output/lib -lz -lssl -lcrypto
LDFLAGS += -lpthread -lm -ldl -lstdc++
LDFLAGS += -Wl,-gc-sections


LIBS += ./hisi_lib/libmpi.a \
		./hisi_lib/lib_hiae.a \
		./hisi_lib/libisp.a \
		./hisi_lib/lib_hiawb.a \
		./hisi_lib/libhi_cipher.a \
		./hisi_lib/libVoiceEngine.a \
		./hisi_lib/libupvqe.a \
		./hisi_lib/libdnvqe.a \
		./hisi_lib/libive.a \
		./hisi_lib/libmd.a \
		./hisi_lib/libsecurec.a \
		./hisi_lib/lib_hidrc.a \
		./hisi_lib/lib_hildci.a \
		./hisi_lib/lib_hidehaze.a \
		./hisi_lib/libhdmi.a \
		./hisi_lib/libsns_imx290.a \
		./hisi_lib/libsns_imx307.a \
		./hisi_lib/libsns_imx307_2l.a \
		./hisi_lib/libsns_imx327.a \
		./hisi_lib/libsns_imx327_2l.a \
		./hisi_lib/libsns_imx335.a \
		./hisi_lib/libsns_imx377.a \
		./hisi_lib/libsns_imx458.a \
		./hisi_lib/libsns_mn34220.a \
		./hisi_lib/libsns_os05a.a \
		./hisi_lib/libsns_os05a_2l.a \
		./hisi_lib/libsns_os05a_2l.a
			


SRC_PATH := $(shell find $(CUR_SRC_DIR) -maxdepth 1 -type d)
$(warning SRC_PATH1: $(SRC_PATH))
#SRC_PATH := $(basename $(patsubst $(CUR_SRC_DIR)/%,%,$(SRC_PATH)))
#$(warning SRC_PATH2: $(SRC_PATH))
#SRC_PATH += ./src/
#$(warning SRC_PATH: $(SRC_PATH))
$(foreach dir,$(SRC_PATH),$(shell mkdir -p ${COMPILE_PATH}/${dir}))

SOURCES := $(foreach dir,$(SRC_PATH),$(wildcard $(dir)/*))
SRCS_C = $(filter %.c,$(SOURCES))
$(warning SRCS_C: $(SRCS_C))
OBJS_C = $(SRCS_C:%.c=$(COMPILE_PATH)/%.o)

SRCS_CPP = $(filter %.cpp,$(SOURCES))
OBJS_CPP = ${SRCS_CPP:%.cpp=$(COMPILE_PATH)/%.o}

OBJS = $(OBJS_C) $(OBJS_CPP)

#$(warning OBJS=$(OBJS))

$(info ZLMAKE_ROOT=$(ZLMAKE_ROOT))
$(info LDFLAGS=$(LDFLAGS))

.PHONY: all clean

all: $(TARGET)


$(TARGET): $(OBJS) $(LIBS)
	@$(CC) -o $@ $(OBJS) $(LIBS) $(ZLMEDIA_LIBS) $(LDFLAGS)
	@cp $(TARGET) /home/alientek/linux/nfs -f


clean:
	$(RM) -f $(OBJS) $(TARGET)
	rm -f  RTSP_H264 ORTP_H264 RTMP_H264 RTSP_LIVE555 ZLMediaServer


${COMPILE_PATH}/%.o : %.cpp
	$(CPP) -c $(CXXFLAGS) $(IFLAGS) $< -o $@

${COMPILE_PATH}/%.o : %.c
	$(CC) -c $(CFLAGS) $(IFLAGS) $< -o $@ 
