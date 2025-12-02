/**
 * @file Ftp.h
 * @author lei.wang (lei.wang@leetx.com)
 * @brief 
 * @version 0.4.6
 * @date 2022-08-25
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#ifndef NXPMC_COMM_FTP_H
#define NXPMC_COMM_FTP_H

#include <stdint.h>

#include "base.h"
#include "udpframe.h"
#include "lfs.h"

#define FTP_VERSION_MAJOR        0
#define FTP_VERSION_MINOR        4
#define FTP_VERSION_REVISION     6
#define _FTP_VERSION(a,b,c)      "v"#a"."#b"."#c
#define FTP_VERSION(a,b,c)       _FTP_VERSION(a,b,c)
#define GET_FTP_VERSION          FTP_VERSION(FTP_VERSION_MAJOR, FTP_VERSION_MINOR, FTP_VERSION_REVISION)

#define FTP_TIME_OUT_US         (1000000)

static const int maxFileBufNum = 2;
static const int iMaxFileNameLen = 128;
static const int iMaxDirNameLen = 128;
static const int iMaxFullPathLen = iMaxDirNameLen + iMaxFileNameLen;
static const int iMaxFtpConnnectionNum = 3;
static const int iMaxFtpDataLen = 4399;
static const int iMaxFileBlockLen = 4096;
static const int RESERVED_FILE_NUM_OFFSET = 6;
static const int BYTES_SKIPPED = 11;  // skip control code, error code, file size, ... block size
typedef enum _FtpState : uint8_t {
    FTP_IDLE,  // waiting for command
    FTP_SUSPENDING,
    FTP_BUSY,
    FTP_COMPLETED,
}FtpState;

enum _FtpErr : uint16_t {
    FTP_ERR_OK                  = 0,
    // 0xF0 stands for MCU's error
    FTP_ERR_FATAL               = 0xF001,  // fatal error
    FTP_ERR_LACK_OF_MEM         = 0xF002,  // no enough memory (malloc)
    FTP_ERR_LACK_OF_SPACE       = 0xF003,  // no enough spare space on disk
    FTP_ERR_INVALID_PATH        = 0xF004,  // path(dir or file) doesn't exist or not supposed to be a file/dir
    FTP_ERR_INVALID_FILE_NAME   = 0xF005,
    FTP_ERR_FILE_OPERATION      = 0xF006,
    FTP_ERR_DIR_OPERATION       = 0xF007,  // dir opening or reading or removing or etc.
    FTP_ERR_REMOVE              = 0xF008,
    FTP_ERR_INCORRECT_MD5       = 0xF009,  // The MD5s don't match
	FTP_ERR_BUSY				= 0xF00A,  // last request hasn't been completed yet
	FTP_ERR_CONNECTION_EXCEEDED	= 0xF00B,  // 
	FTP_ERR_CMD_UNSUPPORTED		= 0xF00C,
    // 0xF1 stands for PC's error
    FTP_ERR_CMD_ID              = 0xF101,  // incorrect command id
    FTP_ERR_REQUEST_TYPE        = 0xF102,  // invalid request type
    FTP_ERR_CONTROL_CODE        = 0xF103,  // incorrect control code
	FTP_ERR_FILE_PATH			= 0xF104,  // file path too long or invalid file name
    FTP_ERR_FILE_INDEX          = 0xF105,  // 
    FTP_ERR_FILE_BLOCK_SIZE     = 0xF106,
};

typedef struct _FileInfo {
    uint32_t    uFileSize;
    uint32_t    uIndexOfFile;
    uint32_t    uBlockSize;
    // uint16_t    uErrorCode;
    uint8_t*    pFileBlockStart;
    void*       pFile;
    char        md5[16];
    char        szFilePath[iMaxFullPathLen];
    char        szTargetDir[iMaxFullPathLen];
    char        szFileName[iMaxFileNameLen];
}stFileInfo;

typedef struct {
	// bool			bBusy;
	FtpState		eState;
	bool        	bContinued;
    bool        	bCanceled;
    bool        	bCompleted;
    int         	iStage;
	uint16_t		uErrorCode;
	uint16_t		uFrameType;
	uint32_t		uControlCode;
	stFileInfo		fileInfo;	
	uint8_t			fileContent[iMaxFileBlockLen];
	sUdpPacket		package;
	uint8_t*		pTxBufHead;  // must be reset to &package.data every time after sending 
	uint8_t*		pTxBufTail;  // must be reset to &package.data every time after sending 
	// int				iOffsetInFile;
	uint64			uLastUpdateTime;
	sConnection*	pConn;
}sFileAccessBuf;

ErrorCode Ftp_LsDir(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode Ftp_FileFromMcuToPC(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode Ftp_FileFromPcToMcu(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode Ftp_DelFile(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
sFileAccessBuf* findFileBuf(sConnection* pConn);
int releaseFileBuf(sFileAccessBuf* pFileBuf);
int  Ftp_Init(lfs_t* lfs);
void Ftp_Fsm(void);
void Ftp_Background(void);

#endif  // NXPMC_COMOM_FTP_H
