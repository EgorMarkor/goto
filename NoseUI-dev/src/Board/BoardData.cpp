#include "BoardData.h"

void *encodeData(void *dst, const void *src, size_t size) {
    char *dstP = (char *)dst, *srcP = (char *)src;
    for (int i = 0; i < size; i += 2) {
        dstP[i + 1] = srcP[i];
        dstP[i] = srcP[i + 1];
    }
    return dst;
}

void MessageInfo::createMessage(const BoardData *data, void *message) const {
    writeFunction(message, (char *)data + dataOffset, writeSize * 2);
}

void MessageInfo::parseMessage(BoardData *data, const void *message) const {
    parseFunction((char *)data + dataOffset, message, readSize * 2);
}
