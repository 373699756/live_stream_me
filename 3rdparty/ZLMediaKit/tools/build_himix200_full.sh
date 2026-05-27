#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

CROSS_PREFIX="${CROSS_PREFIX:-arm-himix200-linux-}"
JOBS="${JOBS:-4}"

OPENSSL_DIR="$ROOT_DIR/openssl-1.1.1w"
OPENSSL_INSTALL="$OPENSSL_DIR/install"
LIBSRTP_DIR="$ROOT_DIR/libsrtp-2.3.0"
LIBSRTP_INSTALL="$LIBSRTP_DIR/install"
USRSCTP_DIR="$ROOT_DIR/usrsctp-git"
USRSCTP_INSTALL="$USRSCTP_DIR/install"
BUILD_DIR="$ROOT_DIR/build"
RELEASE_DIR="$ROOT_DIR/release/linux/Release"

log() {
  printf '\n[%s] %s\n' "$(date '+%F %T')" "$*"
}

require_cmd() {
  if ! command -v "$1" >/dev/null 2>&1; then
    echo "missing command: $1" >&2
    exit 1
  fi
}

prepare_env() {
  require_cmd cmake
  require_cmd make
  require_cmd openssl
  require_cmd "${CROSS_PREFIX}gcc"
  require_cmd "${CROSS_PREFIX}g++"
}

clean_all() {
  log "clean old build artifacts"
  rm -rf "$BUILD_DIR" "$RELEASE_DIR"
  rm -rf "$OPENSSL_DIR/build" "$OPENSSL_INSTALL"
  rm -rf "$LIBSRTP_DIR/build" "$LIBSRTP_INSTALL"
  rm -rf "$USRSCTP_DIR/build" "$USRSCTP_INSTALL"
  rm -f "$ROOT_DIR/CMakeCache.txt"
}

build_openssl() {
  log "build openssl"
  cd "$OPENSSL_DIR"
  make distclean >/dev/null 2>&1 || true
  ./Configure linux-armv4 shared no-asm \
    --cross-compile-prefix="$CROSS_PREFIX" \
    --prefix="$OPENSSL_INSTALL"
  make -j"$JOBS"
  make install_sw
}

build_libsrtp() {
  log "build libsrtp"
  mkdir -p "$LIBSRTP_DIR/build"
  cd "$LIBSRTP_DIR/build"
  cmake .. \
    -DCMAKE_SYSTEM_NAME=Linux \
    -DCMAKE_C_COMPILER="${CROSS_PREFIX}gcc" \
    -DCMAKE_CXX_COMPILER="${CROSS_PREFIX}g++" \
    -DCMAKE_INSTALL_PREFIX="$LIBSRTP_INSTALL" \
    -DBUILD_SHARED_LIBS=ON \
    -DOPENSSL_ROOT_DIR="$OPENSSL_INSTALL" \
    -DOPENSSL_INCLUDE_DIR="$OPENSSL_INSTALL/include" \
    -DOPENSSL_SSL_LIBRARY="$OPENSSL_INSTALL/lib/libssl.so" \
    -DOPENSSL_CRYPTO_LIBRARY="$OPENSSL_INSTALL/lib/libcrypto.so" \
    -DENABLE_OPENSSL=ON
  make -j"$JOBS"
  make install
}

build_usrsctp() {
  log "build usrsctp"
  mkdir -p "$USRSCTP_DIR/build"
  cd "$USRSCTP_DIR/build"
  cmake "$USRSCTP_DIR" \
    -DCMAKE_SYSTEM_NAME=Linux \
    -DCMAKE_C_COMPILER="${CROSS_PREFIX}gcc" \
    -DCMAKE_CXX_COMPILER="${CROSS_PREFIX}g++" \
    -Dsctp_build_shared_lib=1 \
    -DCMAKE_INSTALL_PREFIX="$USRSCTP_INSTALL"
  make -j"$JOBS"
  make install
}

build_zlmediakit() {
  log "build zlmediakit"
  mkdir -p "$BUILD_DIR"
  cd "$BUILD_DIR"
  cmake .. \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT_DIR/cmake/himix200.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DENABLE_API=ON \
    -DENABLE_OPENSSL=ON \
    -DENABLE_HLS=ON \
    -DENABLE_WEBRTC=ON \
    -DENABLE_SCTP=ON \
    -DENABLE_RTPPROXY=ON \
    -DENABLE_FFMPEG=OFF \
    -DENABLE_MYSQL=OFF \
    -DENABLE_MP4=ON \
    -DENABLE_SRT=OFF \
    -DENABLE_MSVC_MT=OFF \
    -DENABLE_PLAYER=OFF \
    -DENABLE_TESTS=OFF \
    -DENABLE_OBJCOPY=ON \
    -DBUILD_SHARED_LIBS=ON \
    -DENABLE_API_STATIC_LIB=OFF \
    -DCMAKE_INSTALL_PREFIX="$ROOT_DIR/install" \
    -DOPENSSL_ROOT_DIR="$OPENSSL_INSTALL" \
    -DOPENSSL_INCLUDE_DIR="$OPENSSL_INSTALL/include" \
    -DOPENSSL_SSL_LIBRARY="$OPENSSL_INSTALL/lib/libssl.so" \
    -DOPENSSL_CRYPTO_LIBRARY="$OPENSSL_INSTALL/lib/libcrypto.so" \
    -DSRTP_INCLUDE_DIRS="$LIBSRTP_INSTALL/include" \
    -DSRTP_LIBRARIES="$LIBSRTP_INSTALL/lib/libsrtp2.so" \
    -DSCTP_INCLUDE_DIRS="$USRSCTP_INSTALL/include" \
    -DSCTP_LIBRARIES="$USRSCTP_INSTALL/lib/libusrsctp.so"
  make -j"$JOBS"
}

generate_default_pem() {
  log "generate default pem"
  mkdir -p "$RELEASE_DIR"
  local key_file cert_file
  key_file="$ROOT_DIR/key.pem"
  cert_file="$ROOT_DIR/cert.pem"
  openssl req -x509 -newkey rsa:2048 -nodes \
    -keyout "$key_file" \
    -out "$cert_file" \
    -days 3650 \
    -subj "/CN=zlmediakit.local"
  cat "$key_file" "$cert_file" > "$RELEASE_DIR/default.pem"
}

show_summary() {
  log "build summary"
  echo "MediaServer: $RELEASE_DIR/MediaServer"
  echo "Config:       $RELEASE_DIR/config.ini"
  echo "Certificate:  $RELEASE_DIR/default.pem"
  echo
  echo "Check cache with:"
  echo "grep -E \"ENABLE_OPENSSL|ENABLE_WEBRTC|OPENSSL_|SRTP_|SCTP_\" \"$BUILD_DIR/CMakeCache.txt\""
}

main() {
  prepare_env
  clean_all
  build_openssl
  build_libsrtp
  build_usrsctp
  build_zlmediakit
  generate_default_pem
  show_summary
}

main "$@"
