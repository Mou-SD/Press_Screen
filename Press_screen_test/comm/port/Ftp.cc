/**
 * @file Ftp.cc
 * @author lei.wang (lei.wang@leetx.com)
 * @brief
 * @version 0.4.6
 * @date 2022-08-25
 *
 * @copyright Copyright (c) 2022
 *
 */
#include "Ftp.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include "base.h"
#include "syslog.h"
#include "udp_port.h"
#include "udp_package.h"
#include "Protocol.h"
#include "lfs.h"
#include "mln_md5.h"
#include "cr_section_macros.h"
#include <stdint.h>
//using std::min;
extern uint64 gSysTimestamp_uS;
static lfs_t* plfs;
static sFileAccessBuf fileBufList[maxFileBufNum];

#ifndef arraySize
#define arraySize(_arr)                (sizeof(_arr) / sizeof(_arr[0]))
#endif
#define fillNetAddr(_addr, _pConn)     ({_addr.sin_family = 2; _addr.sin_addr.s_addr = _pConn->Ip; _addr.sin_port = _pConn->Port;})



extern "C"  void* xmalloc(size_t size);
extern "C" void xfree(void* mem);
extern "C" uint32_t sendto(int s, const void *dataptr, uint32_t size, int flags, const struct sockaddr *to, uint32_t tolen);

int Ftp_Init(lfs_t* lfs) {
    plfs = lfs;
    for (sFileAccessBuf* pFileBuf = fileBufList; pFileBuf < fileBufList + arraySize(fileBufList); ++pFileBuf) {
        releaseFileBuf(pFileBuf);
    }
    dbgPrint(1, 0, "Ftp Initialized, version: %s\n", GET_FTP_VERSION);
    return 0;
}

sFileAccessBuf* findFileBuf(sConnection* pConn) {
    if (!pConn) return NULL;
    for (sFileAccessBuf* pFileBuf = fileBufList; pFileBuf < fileBufList + arraySize(fileBufList); ++pFileBuf) {
        if (pFileBuf->pConn == pConn)
            return pFileBuf;
    }
    return NULL;
}

static sFileAccessBuf* requestFileBuf(sConnection* pConn) {
    if (!pConn) return NULL;
    for (sFileAccessBuf* pFileBuf = fileBufList; pFileBuf < fileBufList + arraySize(fileBufList); ++pFileBuf) {
        if (pFileBuf->eState == FTP_IDLE && pFileBuf->pConn == NULL) {
            pFileBuf->pConn = pConn;
            return pFileBuf;
        }
    }
    return NULL;
}

int releaseFileBuf(sFileAccessBuf* pFileBuf) {
    if (!pFileBuf || pFileBuf->eState == FTP_BUSY) return 0;
    // init pTxBufTail, pTxBufHead
    if (pFileBuf->fileInfo.pFile)
        xfree(pFileBuf->fileInfo.pFile);
    pFileBuf->pConn = NULL;
    pFileBuf->bContinued = false;
    pFileBuf->bCanceled = false;
    pFileBuf->bCompleted = false;
    pFileBuf->iStage = 0;
    pFileBuf->uErrorCode = 0;
    pFileBuf->pTxBufHead = pFileBuf->pTxBufTail = pFileBuf->package.data;
    pFileBuf->eState = FTP_IDLE;
    return 0;
}

static char* findFileNameFromPath(char* pPath, const uint32_t uPathLen, const char cSplit, uint32_t* pFileNameLen) {
	char* pCur = pPath + uPathLen - 1;
    *pFileNameLen = 0;

    if (*pCur != '\0') {
        return NULL;
    }

    while (pCur >= pPath) {
        if (*pCur == cSplit) {
            return pCur + 1;
        }
        --pCur;
        ++*pFileNameLen;
    }

    *pFileNameLen = 0;
    return NULL;
}

static struct sockaddr_in addr;
static ErrorCode sendFtpResponse(sConnection* conn, sTxUdpPacket* pTxFrame, uint32_t channel, int32_t frameIdx, uint16_t frameType, uint8_t controlCode, uint16_t errorCode) {
    assert(conn && pTxFrame);
    pTxFrame->subFrameIdx = frameIdx;
    pTxFrame->ChannelID = channel;
    pTxFrame->FrameType = frameType;

    byte* pSrcStart = (byte*)pTxFrame->data;
    byte* pSrcCurr = (byte*)pTxFrame->data;
    switch (frameType) {
        case 0x8010:
            *(byte*)pSrcCurr = '\0';
            pSrcCurr += 1;
            break;
        case 0x8015:
            *(uint16_t*)pSrcCurr = errorCode;
            pSrcCurr += 2;
            break;
        default:
            *(uint8_t*)pSrcCurr = controlCode;
            pSrcCurr += 1;
            *(uint16_t*)pSrcCurr  = errorCode;
            pSrcCurr += 2;
            break;
    }
    pTxFrame->iFrameLength = (int32_t)(pSrcCurr - pSrcStart) + Package_Head_Length;

    fillNetAddr(addr, conn);
    int nTxBytes = sendto(conn->dgramSocket, (char*)pTxFrame, pTxFrame->iFrameLength, 0, (struct sockaddr*)&addr, sizeof(struct sockaddr));

    // pTxBufHead && pTxBufTail is not used here
    return 0;
}

// 0x8010 inquire file list

ErrorCode Ftp_LsDir(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength) {
    byte* pSrcCurr = pSrcBuf;
    int32_t iFrameIdx = *(int32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip frame index
    uint32_t uChannel = *(uint32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip channel id
    uint16_t uFrameType = *(uint16_t*)pSrcCurr;
    pSrcCurr += 2;  // skip frame type

    uint16_t uErrorCode = FTP_ERR_OK;
    sFileAccessBuf* pFileBuf = findFileBuf(pConn);
    if (pFileBuf) {  // a request is already in process!
        uErrorCode = FTP_ERR_BUSY; goto error;
    }

    pFileBuf = requestFileBuf(pConn);
    if (!pFileBuf) {
        uErrorCode = FTP_ERR_CONNECTION_EXCEEDED; goto error;
    }

    pFileBuf->package.subFrameIdx = iFrameIdx;
    pFileBuf->package.ChannelID = uChannel;
    pFileBuf->package.FrameType = uFrameType;
    pFileBuf->uFrameType = uFrameType;
    pFileBuf->uControlCode = 0x00;
    strncpy((char*)pFileBuf->fileInfo.szFilePath, (char*)pSrcCurr, (uint32_t)iSrcBufLength - (uint32_t)(pSrcCurr - pSrcBuf));
    pFileBuf->fileInfo.szFilePath[iMaxDirNameLen - 1] = '\0';
    pFileBuf->uLastUpdateTime = gSysTimestamp_uS;
    pFileBuf->eState = FTP_BUSY;
    
    return 0;

error:
    dbgPrint(1, 0, "Error occured, error code: 0x%02x\n", uErrorCode);
    releaseFileBuf(pFileBuf);
    sUdpPacket* txFrame = GetTxFrame();
    sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8010, 0, uErrorCode);
    return 0;
}

// 0x8011 upload file to pc

ErrorCode Ftp_FileFromMcuToPC(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength) {
    byte* pSrcCurr = pSrcBuf;
    int32_t iFrameIdx = *(int32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip frame index
    uint32_t uChannel = *(uint32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip channel id
    uint16_t uFrameType = *(uint16_t*)pSrcCurr;
    pSrcCurr += 2;  // skip frame type
    uint8_t uControlCode = *(uint8_t*)pSrcCurr;
    pSrcCurr += 1;  // skip control code

    sFileAccessBuf* pFileBuf = findFileBuf(pConn);
    if (pFileBuf) {
        if (pFileBuf->eState == FTP_BUSY) {  // a request is already in process!
            sUdpPacket* txFrame = GetTxFrame();
            sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8011, uControlCode, FTP_ERR_BUSY);
            return 0;
        }
    } else {
        pFileBuf = requestFileBuf(pConn);
        if (!pFileBuf) {
            sUdpPacket* txFrame = GetTxFrame();
            sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8011, uControlCode, FTP_ERR_CONNECTION_EXCEEDED);
            return 0;
        }
    }

    dbgPrint(1, 0, "frame idx: %d, channel: 0x%04x, Frametype: 0x%02x, controlcode: 0x%01x\n", iFrameIdx, uChannel, uFrameType, uControlCode);
    pFileBuf->package.subFrameIdx = iFrameIdx;
    pFileBuf->package.ChannelID = uChannel;
    pFileBuf->package.FrameType = uFrameType;
    pFileBuf->uFrameType = uFrameType;
    pFileBuf->uControlCode = uControlCode;
    uint16_t uErrorCode = FTP_ERR_OK;
    if (pFileBuf->uControlCode == 0x10) {  // copy the file path
        if (iSrcBufLength < 13) {
            uErrorCode = FTP_ERR_FILE_PATH; goto error;   
        }
        strncpy((char*)pFileBuf->fileInfo.szFilePath, (char*)pSrcCurr, Min(iSrcBufLength - 11, iMaxFullPathLen - 1));
        pFileBuf->fileInfo.szFilePath[iMaxDirNameLen - 1] = '\0';
    } else if (pFileBuf->uControlCode == 0x11) {
        if (iSrcBufLength != 13) {
            uErrorCode = FTP_ERR_CMD_UNSUPPORTED; goto error;   
        }
        pFileBuf->uErrorCode = *(uint16_t*)pSrcCurr;
    } else if (pFileBuf->uControlCode == 0x12) {
        if (iSrcBufLength != 13) {
            uErrorCode = FTP_ERR_CMD_UNSUPPORTED; goto error;   
        }
        pFileBuf->uErrorCode = *(uint16_t*)pSrcCurr;
    } else {
        uErrorCode = FTP_ERR_CMD_UNSUPPORTED;
        goto error;
    }
    dbgPrint(1, 0, "file name: %s\n", pFileBuf->fileInfo.szFilePath);
    pFileBuf->uLastUpdateTime = gSysTimestamp_uS;
    pFileBuf->eState = FTP_BUSY;
    return 0;

error:
    dbgPrint(1, 0, "Error occured, error code: 0x%02x\n", uErrorCode);
    releaseFileBuf(pFileBuf);
    sUdpPacket* txFrame = GetTxFrame();
    sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8011, uControlCode, uErrorCode);
    return 0;
}

// 0x8012 download file from pc
ErrorCode Ftp_FileFromPcToMcu(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength) {
    byte* pSrcCurr = pSrcBuf;
    int32_t iFrameIdx = *(int32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip frame index
    uint32_t uChannel  = *(uint32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip channel id
    uint16_t uFrameType = *(uint16_t*)pSrcCurr;
    pSrcCurr += 2;  // skip frame type
    uint8_t uControlCode = *(uint8_t*)pSrcCurr;
    pSrcCurr += 1;  // skip control code

    sFileAccessBuf* pFileBuf = findFileBuf(pConn);
    if (pFileBuf) {  // a request is already in process!
        if (pFileBuf->eState == FTP_BUSY) {
            sUdpPacket* txFrame = GetTxFrame();
            sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8012, uControlCode, FTP_ERR_BUSY);
            return 0;
        }
    } else {
        pFileBuf = requestFileBuf(pConn);
        if (!pFileBuf) {
            sUdpPacket* txFrame = GetTxFrame();
            sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8012, uControlCode, FTP_ERR_CONNECTION_EXCEEDED);
            return 0;
        }
    }

    dbgPrint(1, 0, "frame idx: %d, channel: 0x%04x, Frametype: 0x%02x, controlcode: 0x%01x\n", iFrameIdx, uChannel, uFrameType, uControlCode);
    pFileBuf->package.subFrameIdx = iFrameIdx;
    pFileBuf->package.ChannelID = uChannel;
    pFileBuf->package.FrameType = uFrameType;
    pFileBuf->uFrameType = uFrameType;
    pFileBuf->uControlCode = uControlCode;

    uint16_t uErrorCode = FTP_ERR_OK;
    if (pFileBuf->uControlCode == 0x20) {  // copy file size and the path
        if (iSrcBufLength < 17) {
            uErrorCode = FTP_ERR_INVALID_PATH; goto error;
        }
        pFileBuf->fileInfo.uFileSize = *(uint32_t*)pSrcCurr;
        pSrcCurr += 4;  // now points to the file path
        uint32_t uFullPathLen = (uint32_t)iSrcBufLength - (uint32_t)(pSrcCurr - pSrcBuf);
        uint32_t uNameLen = 0;
        if (uFullPathLen >= iMaxFullPathLen) {  // path too long
            pFileBuf->fileInfo.szFilePath[0] = pFileBuf->fileInfo.szFileName[0] = pFileBuf->fileInfo.szTargetDir[0] = '\0';
        } else {
            char* pName = NULL;
            if ((pName = findFileNameFromPath((char*)pSrcCurr, uFullPathLen, '/', &uNameLen)) && uFullPathLen - uNameLen <= iMaxDirNameLen) {
                strncpy((char*)pFileBuf->fileInfo.szTargetDir, (char*)pSrcCurr, uFullPathLen - uNameLen);
                pFileBuf->fileInfo.szTargetDir[uFullPathLen - uNameLen] = '\0';  // DirLen = uFullPathLen - uNameLen, which doesn't contain '\0', -1 is unnecessary
                if (uNameLen < iMaxFileNameLen) {
                    strncpy(pFileBuf->fileInfo.szFileName, pName, uNameLen);
                    pFileBuf->fileInfo.szFileName[uNameLen - 1] = '\0';
                    strncpy((char*)pFileBuf->fileInfo.szFilePath, (char*)pSrcCurr, uFullPathLen);
                    pFileBuf->fileInfo.szFilePath[uFullPathLen - 1] = '\0';
                } else {
                    pFileBuf->fileInfo.szFileName[0] = '\0';
                }
            } else {
                pFileBuf->fileInfo.szFilePath[0] = pFileBuf->fileInfo.szFileName[0] = pFileBuf->fileInfo.szTargetDir[0] = '\0';
            }
        }
    } else if (pFileBuf->uControlCode == 0x21) {  // copy file info
        if (iSrcBufLength < 21) {
            uErrorCode = FTP_ERR_INVALID_PATH; goto error;
        }
        pFileBuf->uErrorCode = *(uint16_t*)pSrcCurr;
        pSrcCurr += 2;
        uint32_t uFileIndex = *(uint32_t*)pSrcCurr;
        pSrcCurr += 4;
        uint32_t uBlockSize = *(uint32_t*)pSrcCurr;
        pSrcCurr += 4;  // now points to the file content
        if (uFileIndex != 0 && uFileIndex != pFileBuf->fileInfo.uIndexOfFile + pFileBuf->fileInfo.uBlockSize) {
            uErrorCode = FTP_ERR_FILE_INDEX; goto error;
        } else if (uBlockSize != (uint32_t)iSrcBufLength - (uint32_t)(pSrcCurr - pSrcBuf)) {
            uErrorCode = FTP_ERR_FILE_BLOCK_SIZE; goto error;
        }else if (uBlockSize > (uint32_t)iMaxFileBlockLen) {
            uErrorCode = FTP_ERR_FILE_BLOCK_SIZE; goto error;
        }
        pFileBuf->fileInfo.uIndexOfFile =  uFileIndex;
        pFileBuf->fileInfo.uBlockSize = uBlockSize;
        memcpy(pFileBuf->fileContent, pSrcCurr, uBlockSize);  // memcpy(pFileBuf->package.data, pSrcCurr, uBlockSize);
        pFileBuf->fileInfo.pFileBlockStart = pFileBuf->fileContent;
    } else if (pFileBuf->uControlCode == 0x22) {
        memcpy(pFileBuf->fileInfo.md5, pSrcCurr, sizeof(pFileBuf->fileInfo.md5));
    } else {
        uErrorCode = FTP_ERR_CONTROL_CODE; goto error;
    }
    pFileBuf->uLastUpdateTime = gSysTimestamp_uS;
    pFileBuf->eState = FTP_BUSY;
    return 0;

error:
    dbgPrint(1, 0, "Error occured, error code: 0x%02x\n", uErrorCode);
    releaseFileBuf(pFileBuf);
    sUdpPacket* txFrame = GetTxFrame();
    sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8012, uControlCode, uErrorCode);
    return 0;
}

// 0x8015

ErrorCode Ftp_DelFile(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength) {
    byte* pSrcCurr = pSrcBuf;
    int32_t iFrameIdx = *(int32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip frame index
    uint32_t uChannel  = *(uint32_t*)pSrcCurr;
    pSrcCurr += 4;  // skip channel id
    uint16_t uFrameType = *(uint16_t*)pSrcCurr;
    pSrcCurr += 2;  // skip frame type

    sFileAccessBuf* pFileBuf = findFileBuf(pConn);
    if (pFileBuf) {  // a request is already in process!
        if (pFileBuf->eState == FTP_BUSY) {
            dbgPrint(1, 0, "Error occured, error code: 0x%02x\n", FTP_ERR_BUSY);
            sUdpPacket* txFrame = GetTxFrame();
            sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8015, 0, FTP_ERR_BUSY);
            return 0;
        }
    } else {
        pFileBuf = requestFileBuf(pConn);
        if (!pFileBuf) {
            dbgPrint(1, 0, "Error occured, error code: 0x%02x\n", FTP_ERR_CONNECTION_EXCEEDED);
            sUdpPacket* txFrame = GetTxFrame();
            sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8015, 0, FTP_ERR_CONNECTION_EXCEEDED);
            return 0;
        }
    }

    if (iSrcBufLength < 12) {
        dbgPrint(1, 0, "Error occured, error code: 0x%02x\n", FTP_ERR_INVALID_PATH);
        sUdpPacket* txFrame = GetTxFrame();
        sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8015, 0, FTP_ERR_INVALID_PATH);
        return 0;
    }

    pFileBuf->package.subFrameIdx = iFrameIdx;
    pFileBuf->package.ChannelID = uChannel;
    pFileBuf->package.FrameType = uFrameType;
    pFileBuf->uFrameType = uFrameType;
    pFileBuf->uControlCode = 0x00;
    strncpy((char*)pFileBuf->fileInfo.szFilePath, (char*)pSrcCurr, Min((uint32_t)iSrcBufLength - (uint32_t)(pSrcCurr - pSrcBuf), (uint32_t)iMaxDirNameLen));
    pFileBuf->fileInfo.szFilePath[iMaxDirNameLen - 1] = '\0';
    pFileBuf->uLastUpdateTime = gSysTimestamp_uS;
    pFileBuf->eState = FTP_BUSY;

    // TODO: 0x0015 to be supported
    // pFileBuf = requestFileBuf(pConn);
    // if (1) {  // if (!pFileBuf) {
    //     sUdpPacket* txFrame = GetTxFrame();
    //     sendFtpResponse(pConn, txFrame, uChannel, -1, 0x8015, 0, FTP_ERR_CMD_UNSUPPORTED);
    //     return 0;
    // }

    // pFileBuf->uFrameType = uFrameType;
    // pFileBuf->uLastUpdateTime = gSysTimestamp_uS;
    // pFileBuf->eState = FTP_BUSY;
    return 0;
}

void Ftp_Fsm(void) {
    for (sFileAccessBuf* pFileBuf = fileBufList; pFileBuf < fileBufList + arraySize(fileBufList); ++pFileBuf) {
        switch (pFileBuf->eState) {
            case FTP_IDLE:
                break;
            case FTP_SUSPENDING:  // TODO: there is a package to be sent
                if (pFileBuf->package.iFrameLength > 0) {
                    fillNetAddr(addr, pFileBuf->pConn);
                    sendto(pFileBuf->pConn->dgramSocket, &pFileBuf->package, pFileBuf->package.iFrameLength, 0, (struct sockaddr*)&addr, 0);
                    dbgPrint(1, 0, "Send ftp reply %d bytes, iStage: %d\n", pFileBuf->package.iFrameLength, pFileBuf->iStage);
                    pFileBuf->package.iFrameLength = 0;
                    pFileBuf->pTxBufHead = pFileBuf->pTxBufTail = pFileBuf->package.data;
                }
                if (pFileBuf->bCompleted) {
                    dbgPrint(1, 0, "Completed\n");
                    releaseFileBuf(pFileBuf);
                } else if (pFileBuf->bContinued) {
                    dbgPrint(1, 0, "Continued\n");
                    pFileBuf->eState = FTP_BUSY;
                } else {
                    dbgPrint(1, 0, "Return to IDLE\n");
                    pFileBuf->eState = FTP_IDLE;  // wait for next command
                }
                break;
            case FTP_BUSY:
                break;
            case FTP_COMPLETED:
                releaseFileBuf(pFileBuf);
                break;
            default:
                break;
        }
        // TODO: timeout handling
        // if (FTP_IDLE != pFileBuf->eState && gSysTimestamp_uS - pFileBuf->uLastUpdateTime > FTP_TIME_OUT_US) {
        //     releaseFileBuf(pFileBuf);
        //     dbgPrint(1, 0, "Filebuf is released because of timeout\n");
        // }
    }
}

static int getSpareSpaceOnDisk(lfs_t* lfs) {
    int iUsedBlockNum = lfs_fs_size(lfs);
    if (iUsedBlockNum < 0)
        return -1;
    return ((int)lfs->cfg->block_count - iUsedBlockNum) * 4096;
}

static int createPathIfNotExist(lfs_t* lfs, const char* path) {
    char temp[iMaxFullPathLen];
    memset(temp, 0, sizeof(temp));
    size_t len = strlen(path);
    strncpy(temp, path, len - 1);
    char* p = temp + len - 1;
    int res = LFS_ERR_NOENT;
    lfs_dir_t dir;
    while (p >= temp) {
        res = lfs_dir_open(lfs, &dir, temp);
        if (LFS_ERR_OK == res) {
            lfs_dir_close(lfs, &dir);
            return 0;
        } else if (LFS_ERR_NOENT) {
            res = lfs_mkdir(lfs, temp);
            if (LFS_ERR_OK != res)
                break;
        } else {
            break;
        }

        while (*p != '/' && p > temp) --p;
        *p = '\0';
        if (p == temp) return 0;

    }
    return -1;
}

)
static int makeFtpFrameHead(sFileAccessBuf* pFileBuf, const uint8_t uControlCode, uint8_t* pSendBuf) {
    uint8_t* pCur = pSendBuf;

    switch (uControlCode) {
        case 0xFF:
            if (pFileBuf->uFrameType == 0x10) {  // 0x8010 doesn't contain an error code

            } else if (pFileBuf->uFrameType == 0x15) {
                *(uint16_t*)pCur = pFileBuf->uErrorCode;
                pCur += 2;
            }
            break;
        case 0x90:
            *(uint8_t*)pCur = uControlCode;
            pCur += 1;
            *(uint16_t*)pCur = pFileBuf->uErrorCode;
            pCur += 2;
            *(uint32_t*)pCur = pFileBuf->fileInfo.uFileSize;
            pCur += 4;
            break;
        case 0x91:
            *(uint8_t*)pCur = uControlCode;
            pCur += 1;
            *(uint16_t*)pCur = pFileBuf->uErrorCode;
            pCur += 2;
            if (pFileBuf->uErrorCode)
                break;
            // *(uint32_t*)pCur = pFileBuf->fileInfo.uFileSize;
            // pCur += 4;
            *(uint32_t*)pCur = pFileBuf->fileInfo.uIndexOfFile;
            pCur += 4;
            *(uint32_t*)pCur = pFileBuf->fileInfo.uBlockSize;
            pCur += 4;
            break;
        case 0x92:
            *(uint8_t*)pCur = uControlCode;
            pCur += 1;
            break;
        case 0xA0:
        case 0xA1:
        case 0xA2:
            *(uint8_t*)pCur = uControlCode;
            pCur += 1;
            *(uint16_t*)pCur = pFileBuf->uErrorCode;
            pCur += 2;
            // if (pFileBuf->uErrorCode)
            break;
        default:
            dbgPrint(1, 0, "%s: it's not supposed to come to this case\n", __FUNCTION__);
            break;
    }
    
    pFileBuf->package.FrameType |= 0x8000;

    return (int)(pCur - pSendBuf);
}

void Ftp_Background(void) {
    int iTempLen = 0;
    int iReadFileSize;
    static mln_md5_t mlnMd5;  // BUG: every request should use independent md5 to support multi connections

    for (sFileAccessBuf* pFileBuf = fileBufList; pFileBuf < fileBufList + arraySize(fileBufList); ++pFileBuf) {
        if (FTP_BUSY != pFileBuf->eState) continue;
        switch (pFileBuf->uFrameType) {
            case 0x10: {  // 0x0010 fetch file list
                bool bIsFile;
                int iFileNum = 0;
                int iRes = 0;
                lfs_dir_t dir;
                struct lfs_info info;
                if (LFS_ERR_OK == lfs_dir_open(plfs, &dir, pFileBuf->fileInfo.szFilePath)) {
                    dbgPrint(1, 0, "Open directory: %s\n", pFileBuf->fileInfo.szFilePath);
                    pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0xFF, pFileBuf->pTxBufTail);
                    pFileBuf->pTxBufTail += RESERVED_FILE_NUM_OFFSET;  // make space for 12345|
                    while ((iRes = lfs_dir_read(plfs, &dir, &info)) != 0) {  // TODO: boundary protect
                        if (iRes < 0) {
                            dbgPrint(1, 0, "Error reading directory: %i\n", iRes);
                            pFileBuf->uErrorCode = FTP_ERR_DIR_OPERATION;
                            pFileBuf->eState = FTP_SUSPENDING;
                            break;
                        }
                        bIsFile = info.type == LFS_TYPE_REG;
                        dbgPrint(1, 0, "%4s: %30s, size: %d\n", bIsFile ? "file" : "dir", info.name, bIsFile ? info.size : 0);
                        iTempLen = sprintf((char*)pFileBuf->pTxBufTail, "%s,%s,%d;", info.name, bIsFile ? "file" : "path", bIsFile ? info.size : 0);
                        pFileBuf->pTxBufTail += iTempLen;
                        ++iFileNum;
                    }
                    char szTempStr[RESERVED_FILE_NUM_OFFSET + 1];
                    sprintf(szTempStr, "%05d|", iFileNum);
                    memcpy(pFileBuf->pTxBufHead, szTempStr, RESERVED_FILE_NUM_OFFSET);  // reserve 10 bytes for frame head
                    *(uint8_t*)pFileBuf->pTxBufTail = '\0';
                    pFileBuf->pTxBufTail += 1;  // string end with '\0'
                    pFileBuf->package.iFrameLength = pFileBuf->pTxBufTail - pFileBuf->pTxBufHead + Package_Head_Length;
                    iRes = lfs_dir_close(plfs, &dir);
                    if (iRes) dbgPrint(1, 0, "Error closing directory: %i\n", iRes);
                } else {
                    pFileBuf->uErrorCode = FTP_ERR_INVALID_PATH;  // path doesn't exit
                    pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0xFF, pFileBuf->pTxBufTail);
                    pFileBuf->package.iFrameLength = pFileBuf->pTxBufTail - pFileBuf->pTxBufHead + Package_Head_Length;
                }
                pFileBuf->bCompleted = true;
                pFileBuf->eState = FTP_SUSPENDING;
            } break;
            case 0x11: {  // 0x0011 upload file to pc  // TODO: support control code 0x11
                int err = 0;
                int uFileSize;
                lfs_soff_t fileOffSet = 0;
                switch (pFileBuf->iStage) {
                    case 0:  // open file
                        pFileBuf->fileInfo.uFileSize = 0;
                        pFileBuf->fileInfo.uIndexOfFile = 0;
                        pFileBuf->fileInfo.uBlockSize = 0;
                        if (!(pFileBuf->fileInfo.pFile = xmalloc(sizeof(lfs_file_t)))) {  // TODO: could use static mem here
                            dbgPrint(1, 0, "No enough memory for pFile\n");
                            pFileBuf->uErrorCode = FTP_ERR_LACK_OF_MEM;
                            goto abort0x11;
                        }
                        if (LFS_ERR_OK == (err = lfs_file_open(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile, pFileBuf->fileInfo.szFilePath, LFS_O_RDONLY))) {
                            dbgPrint(1, 0, "Open file: %s, %d\n", pFileBuf->fileInfo.szFilePath, err);
                            // uFileSize = lfs_file_size(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            // if (uFileSize < 0) {
                            //     dbgPrint(1, 0, "Error fetching file size, %d\n", uFileSize);
                            //     pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;  // cant't get the size of file
                            //     lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            //     goto abort0x11;
                            // } else {
                            //     dbgPrint(1, 0, "Get file size: %d Bytes\n", uFileSize);
                            //     pFileBuf->uErrorCode = FTP_ERR_OK;
                            //     pFileBuf->fileInfo.uFileSize = uFileSize;
                            //     mln_md5_init(&mlnMd5);
                            //     pFileBuf->iStage = 1;
                            // }
                        } else if (err == LFS_ERR_ISDIR || err == LFS_ERR_NOENT) {
                            dbgPrint(1, 0, "Entry is a dir rather than a file, or file doesn't exist, err: %d\n", err);
                            pFileBuf->uErrorCode = FTP_ERR_INVALID_PATH;
                            goto abort0x11;
                        } else {
                            dbgPrint(1, 0, "Error opening file: %s, %d, %s, %s\n", pFileBuf->fileInfo.szFilePath, err, __FUNCTION__, __LINE__);
                            pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;  // can't open file
                            goto abort0x11;
                        }
                        // no break needed here
                    case 1:  // 0x0010 0x10 reply file size
                        if (pFileBuf->uControlCode != 0x10) {
                            dbgPrint(1, 0, "Incorrect control code: 0x%02x\n", pFileBuf->uControlCode);
                            pFileBuf->uErrorCode = FTP_ERR_CONTROL_CODE;  // control code 0x11 means terminating the transfer process
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x11;
                        }
                        uFileSize = lfs_file_size(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                        if (uFileSize < 0) {
                            dbgPrint(1, 0, "Error fetching file size, %d\n", uFileSize);
                            pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;  // cant't get the size of file
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x11;
                        } else {
                            mln_md5_init(&mlnMd5);
                            dbgPrint(1, 0, "Get file size: %d Bytes\n", uFileSize);
                            pFileBuf->uErrorCode = FTP_ERR_OK;
                            pFileBuf->fileInfo.uFileSize = uFileSize;
                            pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0x90, pFileBuf->pTxBufTail);
                            pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                            pFileBuf->iStage = 2;  // switch stage
                        }
                        break;
                    case 2:  // send file blocks
                        if (pFileBuf->uControlCode != 0x11) {
                            dbgPrint(1, 0, "Incorrect control code: 0x%02x\n", pFileBuf->uControlCode);
                            pFileBuf->uErrorCode = FTP_ERR_CONTROL_CODE;  // control code 0x11 means terminating the transfer process
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x11;
                        }
                        if (pFileBuf->uErrorCode != 0) {  // abort transmission
                            dbgPrint(1, 0, "Transmission aborted by pc, error code: 0x%0x\n", pFileBuf->uErrorCode);
                            pFileBuf->uErrorCode = FTP_ERR_OK;
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x11;
                        }
                        fileOffSet = lfs_file_tell(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);  // check wheather reading reach the end of the file, if so, then generate a checksum instead
                        if (fileOffSet < 0) {
                            dbgPrint(1, 0, "Error file telling\n");
                            pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;  // can't tell file
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x11;
                        } else if (fileOffSet < (lfs_soff_t)pFileBuf->fileInfo.uFileSize || pFileBuf->fileInfo.uFileSize == 0) {  // file is not completely read
                            // read 1024 bytes one time
                            iReadFileSize = lfs_file_read(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile, pFileBuf->pTxBufTail + BYTES_SKIPPED, 1024);  // skip control code ... block size// TODO: 
                            if (iReadFileSize < 0) {
                                dbgPrint(1, 0, "Error file reading, %d\n", iReadFileSize);
                                pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;
                                pFileBuf->fileInfo.uBlockSize = 0;
                                lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                                pFileBuf->bContinued = false;
                                goto abort0x11;
                            } else {  // success
                                pFileBuf->uErrorCode = FTP_ERR_OK;
                                mln_md5_calc(&mlnMd5, (mln_u8ptr_t)pFileBuf->pTxBufTail + BYTES_SKIPPED, iReadFileSize, (mln_u32_t)(fileOffSet + iReadFileSize == pFileBuf->fileInfo.uFileSize));  // skip control code ... block size
                                pFileBuf->fileInfo.uBlockSize = iReadFileSize;
                                pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0x91, pFileBuf->pTxBufTail);
                                pFileBuf->pTxBufTail += iReadFileSize;
                                pFileBuf->fileInfo.uIndexOfFile += pFileBuf->fileInfo.uBlockSize;  // update file index for next reply
                                pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                                dbgPrint(1, 0, "File cursor at index: %d, block size: %d bytes\n", pFileBuf->fileInfo.uIndexOfFile, pFileBuf->fileInfo.uBlockSize);
                                // pFileBuf->bContinued = true;
                                pFileBuf->iStage = pFileBuf->fileInfo.uIndexOfFile == pFileBuf->fileInfo.uFileSize ? 3 : pFileBuf->iStage;  // switch stage
                            }
                        }
                        break;
                    case 3:  // send md5
                        if (pFileBuf->uControlCode != 0x12) {
                            dbgPrint(1, 0, "Stage 3, Incorrect control code: 0x%02x\n", pFileBuf->uControlCode);
                            pFileBuf->uErrorCode = FTP_ERR_CONTROL_CODE;
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x11;
                        }
                        dbgPrint(1, 0, "File uploading completed, close file.\n");
                        pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0x92, pFileBuf->pTxBufTail);
                        mln_md5_tobytes(&mlnMd5, (mln_u8ptr_t)pFileBuf->fileInfo.md5, 16);
                        dbgPrint(1, 0, "File MD5: ");
                        mln_md5_dump(&mlnMd5);
                        memcpy(pFileBuf->pTxBufTail, pFileBuf->fileInfo.md5, sizeof(pFileBuf->fileInfo.md5));
                        pFileBuf->pTxBufTail += sizeof(pFileBuf->fileInfo.md5);
                        pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                        lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                        xfree(pFileBuf->fileInfo.pFile);
                        pFileBuf->fileInfo.pFile = NULL;
                        pFileBuf->bCompleted = true;
                        pFileBuf->iStage = 0;
                        break;
                    default:
                        break;
                }
                pFileBuf->eState = FTP_SUSPENDING;
                break;
abort0x11:
                dbgPrint(1, 0, "Process 0x0011 aborted, iStage: %d, error code: 0x%04x\n", pFileBuf->iStage, pFileBuf->uErrorCode);
                pFileBuf->iStage = 0;
                pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, pFileBuf->uControlCode | 0x80, pFileBuf->pTxBufTail);
                pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                xfree(pFileBuf->fileInfo.pFile);
                pFileBuf->fileInfo.pFile = NULL;
                pFileBuf->bCompleted = true;
                pFileBuf->eState = FTP_SUSPENDING;
            } break;
            case 0x12: {  // 0x0012 download file from pc
                switch (pFileBuf->iStage) {
                    case 0:  // stage 0x20  confirm
                        if (pFileBuf->uControlCode != 0x20) {
                            dbgPrint(1, 0, "Incorrect control code: 0x%02x\n", pFileBuf->uControlCode);
                            pFileBuf->uErrorCode = FTP_ERR_CONTROL_CODE;
                            goto abort0x12;
                        }
                        if ((int)pFileBuf->fileInfo.uFileSize > getSpareSpaceOnDisk(plfs)) {  // check if there is enough space in the little fs
                            dbgPrint(1, 0, "No enough space on disk\n");
                            pFileBuf->uErrorCode = FTP_ERR_LACK_OF_SPACE;
                            goto abort0x12;
                        }
                        if (!(pFileBuf->fileInfo.pFile = xmalloc(sizeof(lfs_file_t)))) {  // TODO: could use static mem here
                            dbgPrint(1, 0, "No enough memory for pFile\n");
                            pFileBuf->uErrorCode = FTP_ERR_LACK_OF_MEM;
                            goto abort0x12;
                        } else {
                            if (pFileBuf->fileInfo.szFilePath[0] == '\0' || pFileBuf->fileInfo.szTargetDir[0] == '\0') {
                                pFileBuf->uErrorCode = FTP_ERR_INVALID_PATH;
                                goto abort0x12;
                            }
                            if (pFileBuf->fileInfo.szFileName[0] == '\0') {
                                pFileBuf->uErrorCode = FTP_ERR_INVALID_FILE_NAME;
                                goto abort0x12;
                            }
                            // TODO: create the dir if not exists
                            // if (0 != createPathIfNotExist(plfs, pFileBuf->fileInfo.szTargetDir)) {
                            //     pFileBuf->uErrorCode = FTP_ERR_DIR_OPERATION;
                            //     goto abort0x12;
                            // }
                            strcat(pFileBuf->fileInfo.szTargetDir, ".temp#$@!");
                            // TODO: 1. create a new file, 2. overrite a file
                            // if the operation doesn't cover the whole file, the md5 is
                            int err = lfs_file_open(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile, pFileBuf->fileInfo.szTargetDir, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC);
                            if (LFS_ERR_OK == err) {  // no error
                                dbgPrint(1, 0, "Open file: %s\n", pFileBuf->fileInfo.szTargetDir);
                                dbgPrint(1, 0, "Ready to receive a %d bytes file: %s\n", pFileBuf->fileInfo.uFileSize, pFileBuf->fileInfo.szFilePath);
                                mln_md5_init(&mlnMd5);
                                pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0xA0, pFileBuf->pTxBufTail);
                                pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                                pFileBuf->iStage = 1;
                            } else if (LFS_ERR_NOENT == err) {  // dir doesn't exist
                                // TODO: check if the path exists, if not, create the directory, then open the file
                                dbgPrint(1, 0, "Path: %s doesn't exist\n", pFileBuf->fileInfo.szTargetDir);
                                pFileBuf->uErrorCode = FTP_ERR_INVALID_PATH;  // directory doesn't exist
                                goto abort0x12;
                            } else {
                                dbgPrint(1, 0, "Error opening file: %s\n", pFileBuf->fileInfo.szTargetDir);
                                pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;  // can't open file
                                goto abort0x12;
                            }
                        }
                        break;
                    case 1:  // stage 0x21  receiving file blocks
                        if (pFileBuf->uControlCode != 0x21) {
                            dbgPrint(1, 0, "Incorrect control code: 0x%02x\n", pFileBuf->uControlCode);
                            pFileBuf->uErrorCode = FTP_ERR_CONTROL_CODE;
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x12;
                        }
                        if (pFileBuf->uErrorCode != 0) {
                            dbgPrint(1, 0, "The transfer has been aborted by nc\n");
                            pFileBuf->uErrorCode = FTP_ERR_OK;
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x12;
                        }
                        dbgPrint(1, 0, "Start to write block, index: %d, block size: %d bytes\n", pFileBuf->fileInfo.uIndexOfFile, pFileBuf->fileInfo.uBlockSize);
                        if (lfs_file_write(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile, pFileBuf->fileInfo.pFileBlockStart, pFileBuf->fileInfo.uBlockSize) == pFileBuf->fileInfo.uBlockSize) {
                            dbgPrint(1, 0, "Success to write a %d bytes block", pFileBuf->fileInfo.uBlockSize);
                            mln_md5_calc(&mlnMd5, (mln_u8ptr_t)pFileBuf->fileInfo.pFileBlockStart, pFileBuf->fileInfo.uBlockSize, (mln_u32_t)(pFileBuf->fileInfo.uIndexOfFile + pFileBuf->fileInfo.uBlockSize == pFileBuf->fileInfo.uFileSize));
                            pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0xA1, pFileBuf->pTxBufHead);
                            pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                            if (pFileBuf->fileInfo.uIndexOfFile + pFileBuf->fileInfo.uBlockSize == pFileBuf->fileInfo.uFileSize) {
                                pFileBuf->iStage = 2;
                            }
                        } else {
                            dbgPrint(1, 0, "Error writing block, error code: 0x%04x\n", pFileBuf->uErrorCode);
                            pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;  // can't write file
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x12;
                        }
                        break;
                    case 2:  // stage 0x22  check md5, if md5 ok, replace the old file with the temp file
                        if (pFileBuf->uControlCode != 0x22) {
                            dbgPrint(1, 0, "Incorrect control code: 0x%02x\n", pFileBuf->uControlCode);
                            pFileBuf->uErrorCode = FTP_ERR_CONTROL_CODE;
                            lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                            goto abort0x12;
                        }
                        lfs_file_close(plfs, (lfs_file_t*)pFileBuf->fileInfo.pFile);
                        dbgPrint(1, 0, "Finish file receiving, close file: %s.\n", pFileBuf->fileInfo.szTargetDir);
                        uint8_t caculatedMd5[16];
                        mln_md5_tobytes(&mlnMd5, caculatedMd5, 16);
                        dbgPrint(1, 0, "File MD5: ");
                        mln_md5_dump(&mlnMd5);
                        pFileBuf->uErrorCode = mln_md5_compare(caculatedMd5, (mln_u8ptr_t)pFileBuf->fileInfo.md5, sizeof(pFileBuf->fileInfo.md5)) ? FTP_ERR_OK : FTP_ERR_INCORRECT_MD5;  // md5校验不匹配
                        dbgPrint(1, 0, "The file MD5s %s\n", pFileBuf->uErrorCode ? "don't match" : "match");
                        if (pFileBuf->uErrorCode == 0) {
                            int iRes = lfs_remove(plfs, pFileBuf->fileInfo.szFilePath);
                            if (1) {
                                dbgPrint(1, 0, "%s: %s\n", LFS_ERR_OK == iRes ? "Removed" : "Error removing", pFileBuf->fileInfo.szFilePath);
                                // pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;
                                // goto abort0x12;
                            }
                            iRes = lfs_rename(plfs, pFileBuf->fileInfo.szTargetDir, pFileBuf->fileInfo.szFilePath);
                            if (LFS_ERR_OK != iRes) {
                                dbgPrint(1, 0, "Error renaming file: %s -> %s\n", pFileBuf->fileInfo.szTargetDir, pFileBuf->fileInfo.szFilePath);
                                pFileBuf->uErrorCode = FTP_ERR_FILE_OPERATION;
                            }
                        }
                        xfree(pFileBuf->fileInfo.pFile);
                        pFileBuf->fileInfo.pFile = NULL;
                        pFileBuf->bCompleted = true;
                        pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0xA2, pFileBuf->pTxBufHead);
                        pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                        break;
                }
                pFileBuf->eState = FTP_SUSPENDING;
                break;
abort0x12:
                dbgPrint(1, 0, "Process 0x0012 aborted, iStage: %d, error code: 0x%04x\n", pFileBuf->iStage, pFileBuf->uErrorCode);
                pFileBuf->iStage = 0;
                pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, pFileBuf->uControlCode | 0x80, pFileBuf->pTxBufTail);
                pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                xfree(pFileBuf->fileInfo.pFile);
                pFileBuf->fileInfo.pFile = NULL;
                pFileBuf->bCompleted = true;
                pFileBuf->eState = FTP_SUSPENDING;
            } break;
            case 0x15: {  // remove file
                // TODO: support wildcard charactor
                // TODO: check if the path is a dir or file, if it is a dir, then remove all files under the dir
                // if it is a file, check if the path contains a wildcard
                dbgPrint(1, 0, "Removing: %s\n", pFileBuf->fileInfo.szFilePath);
                if (LFS_ERR_OK == lfs_remove(plfs, pFileBuf->fileInfo.szFilePath)) {
                    dbgPrint(1, 0, "Success to remove: %s\n", pFileBuf->fileInfo.szFilePath);
                } else {
                    dbgPrint(1, 0, "Error removing: %s\n", pFileBuf->fileInfo.szFilePath);
                    pFileBuf->uErrorCode = FTP_ERR_REMOVE;  // failed to remove file
                }
                pFileBuf->pTxBufTail += makeFtpFrameHead(pFileBuf, 0xFF, pFileBuf->pTxBufHead);
                pFileBuf->package.iFrameLength = (int32_t)(pFileBuf->pTxBufTail - pFileBuf->pTxBufHead) + Package_Head_Length;
                pFileBuf->bCompleted = true;
                pFileBuf->eState = FTP_SUSPENDING;
            } break;
            default: {

            } break;
        }
    }
}
