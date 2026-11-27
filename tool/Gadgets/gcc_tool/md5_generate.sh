#!/bin/bash

SOURCE_BIN="$1"
SOURCE_DIR=`dirname $SOURCE_BIN`
SOURCE_BASE_NAME=`basename  $SOURCE_BIN`

SOURCE_NAME=`echo $SOURCE_BASE_NAME|cut -d '.' -f1`
VERSION_FILE="$2"
echo $SOURCE_BIN
echo "DEBUG: Source File Path: $SOURCE_BIN"

MD5_CMD=""

# 1. 优先检查是否存在 'md5sum' (Linux/WSL/Mac/Git Bash 通用)
if command -v md5sum >/dev/null 2>&1; then
    MD5_CMD="md5sum"
# 2. 如果找不到，再尝试 'md5' (MacOS 有时只用 md5)
elif command -v md5 >/dev/null 2>&1; then
    MD5_CMD="md5"
# 3. 最后尝试显式的 'md5sum.exe' (极罕见的 Windows 环境)
elif command -v md5sum.exe >/dev/null 2>&1; then
    MD5_CMD="md5sum.exe"
else
    echo "❌ Error: No MD5 checksum tool found (checked md5sum, md5, md5sum.exe)."
    exit 1
fi

#echo "🔧 Using MD5 tool: $MD5_CMD"

# 计算 MD5 (同时兼容 Linux 和 MacOS 的输出格式差异)
# Linux 输出: hash  filename
# MacOS 输出: MD5 (filename) = hash
if [[ "$MD5_CMD" == "md5" ]]; then
    # MacOS 格式处理
    MD5_STR=$($MD5_CMD "$SOURCE_BIN" | awk -F ' = ' '{print $2}')
else
    # Linux/Windows 标准格式处理
    MD5_STR=$($MD5_CMD "$SOURCE_BIN" | awk '{print $1}')
fi

# MD5_STR=`md5sum $SOURCE_BIN | awk '{print $1}'`

#echo $MD5_STR

MAJOR=$(awk '/^#define[[:space:]]+VERSION_MAJOR[[:space:]]+/ {print $3}' "$VERSION_FILE")
MINOR=$(awk '/^#define[[:space:]]+VERSION_MINOR[[:space:]]+/ {print $3}' "$VERSION_FILE")
REVISION=$(awk   '/^#define[[:space:]]+VERSION_REVISION[[:space:]]+/ {print $3}' "$VERSION_FILE")
BUILDNUM=$(awk '/^#define[[:space:]]+VERSION_BUILDNUM[[:space:]]+/ {print $3}' "$VERSION_FILE")
GCID=$(awk '/^#define[[:space:]]+VERSION_GCID[[:space:]]+/ {print $3}' "$VERSION_FILE"  | sed 's/^0[xX]//')
#version="${MAJOR}.${MINOR}.${REVISION}.${BUILDNUM}-${GCID}"
#echo "$version"
# echo $MAJOR
# echo $MINOR
# echo $REVISION
# echo $BUILDNUM
# echo $GCID
# echo $CUSTOMER_NAME

IMAGE_NAME=$SOURCE_DIR/$SOURCE_NAME-v$MAJOR.$MINOR.$REVISION.$BUILDNUM-$GCID-$MD5_STR.bin
echo $IMAGE_NAME
#cp $SOURCE_BIN $IMAGE_NAME
mv $SOURCE_BIN $IMAGE_NAME
#rm -f "./bin/"$1".bin"
#git checkout $VERSION_FILE
