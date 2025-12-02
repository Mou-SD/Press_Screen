/*
 * StrCommand.h
 *
 *  Created on: 2022年7月7日
 *      Author: Administrator
 */

#ifndef STRCOMMAND_H_
#define STRCOMMAND_H_



#define  CMD_STRING_BUFFER_LENGTH  1024



typedef struct sStrCmd {
	int iCmdIndex;
	char szCmdStr[CMD_STRING_BUFFER_LENGTH];
	int iReturnIndex;
	char szReturnStr[CMD_STRING_BUFFER_LENGTH];
} sStrCmd;



extern sStrCmd gStrCmd;

//#ifdef __cplusplus
//}
//#endif





#endif /* STRCOMMAND_H_ */
