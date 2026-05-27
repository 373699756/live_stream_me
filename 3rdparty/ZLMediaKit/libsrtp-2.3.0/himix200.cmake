# 设置交叉编译的目标平台
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

# 设置交叉编译工具链
set(CMAKE_C_COMPILER /opt/arm-himix200-linux/bin/arm-himix200-linux-gcc)
set(CMAKE_CXX_COMPILER /opt/arm-himix200-linux/bin/arm-himix200-linux-g++)

# 设置目标平台的 sysroot (如果有的话)
#set(CMAKE_FIND_ROOT_PATH /home/cp/cross_compile_tool/arm-himix200v002-linux/sysroot)

# 指定交叉编译库和头文件的位置
#set(CMAKE_INCLUDE_PATH /home/alientek/hisi/ZLMediaKit/openssl-1.1.1w/install/include /home/alientek/hisi/ZLMediaKit/zlib-1.3.1/install/include)
#set(CMAKE_LIBRARY_PATH /home/alientek/hisi/ZLMediaKit/openssl-1.1.1w/install/lib /home/alientek/hisi/ZLMediaKit/zlib-1.3.1/install/lib)

# 设置交叉编译时的 flags
set(CMAKE_C_FLAGS "-fPIC")
set(CMAKE_CXX_FLAGS "-fPIC")

# 禁用 CMake 自动搜索 pkg-config
set(PKG_CONFIG_EXECUTABLE /bin/false)
