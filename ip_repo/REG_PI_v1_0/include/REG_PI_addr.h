/*
 * File Name:         hdl_prj\ipcore\REG_PI_v1_0\include\REG_PI_addr.h
 * Description:       C Header File
 * Created:           2026-11-13 09:37:08
*/

#ifndef REG_PI_H_
#define REG_PI_H_

#define  IPCore_Reset_REG_PI       0x0  //write 0x1 to bit 0 to reset IP core
#define  IPCore_Enable_REG_PI      0x4  //enabled (by default) when bit 0 is 0x1
#define  IPCore_Timestamp_REG_PI   0x8  //contains unique IP timestamp (yymmddHHMM): 2611130937
#define  Consigna_Data_REG_PI      0x100  //data register for Inport Consigna
#define  P_Data_REG_PI             0x104  //data register for Inport P
#define  I_Data_REG_PI             0x108  //data register for Inport I

#endif /* REG_PI_H_ */
