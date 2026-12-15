extern "C" {
#pragma readonly_strings on
#pragma dont_inline on
#pragma bool off
#include "sub_unit_internal.h"
#ifndef ZOIDS_PORT64
__asm__(".set __OSBusClock, 0x800000F8"); /* port64: a real variable in the port layer */
#endif
typedef struct UsbSend {
    s32 pad0[4];
    s32 flag;
    s32 f14;
    s32 f18;
    s32 rest[10];
} UsbSend;
typedef struct UsbRecv {
    u8 flag;
    u8 pad0;
    u16 api;
    u16 sub;
    u16 pad1;
    s32 size;
    u8 *ptr;
    s32 f10;
    s32 done;
    s32 f18[2];
    s32 f20;
    s32 f24;
    s32 f28[2];
    u8 data[20];
} UsbRecv;
#pragma force_active on
s32 CardWorkArea[10240];
s32 CardWorkArea2[10240];
CARDStat MemCardStatInfo;
u8 MemCardAdr[24582] __attribute__((aligned(32))) ;
CARDFileInfo MemCardFileInfo __attribute__((aligned(8))) ;
u8 MemCardSaveArea0[90112] __attribute__((aligned(32))) ;
UsbSend tea_usbsend;
UsbRecv tea_usbrecv;
u8 hioRecvBuf[8192];
s32 hioSendBuf[8192] __attribute__((aligned(32))) ;
s32 apiSendBuf[8192];
s32 thread[196];
s32 ThreadStack[1024];
s32 TEA_mccbuf[1024] __attribute__((aligned(32))) ;
s32 dat55[2048];
s32 mcchioThreadStack[1024];
s32 mcchiothread[196];
s32 EventThreadStack[1024];
s32 Eventthread[196];
s32 dummy_card02[10];
s32 dummy_card01[10];
u8 MemCardTitle2[33];
u8 MemCardTitle1[33];
s32 MemCardSaveArea[22528] __attribute__((aligned(32))) ;
s32 dummy_card00[10];
/* port64: was static */ void *pTcmdList; /* port64: a pointer (readPtcl.c) */
/* port64: was static */ void *pTtexGroup; /* port64: a pointer (readPtcl.c) */
/* port64: was static */ void *pTref; /* port64: a pointer (readPtcl.c) */
s32 MemcardNowSlot;
s32 MemCardError;
s32 ZoidFileBroken;
u16 hioRecvPoint;
volatile s32 hioBusy;
volatile s32 hioReady;
s32 hioMsg;
u16 hioSize;
u16 hioSum;
s32 hioErrNo;
s32 hioErrSend;
u8 hiocontrolCode;
s32 g_mail_waiting __attribute__((aligned(8))) ;
s32 MemCardFileFnNo;
s32 MemCardOn[2];
s32 MemCardFreeDir;
s32 MemCardFreeSize;
s32 MemCardLength;
u32 MemCardSectorSize;
s32 MemCardStatus[2];
s32 TEA_after_vsync;
s64 TEA_time_setm;
s64 TEA_time_set;
s32 vsyncN;
#pragma force_active off

#pragma dont_inline on
#pragma force_active on
u32 bitTBL[14] = {
    1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 
    0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 
};
#pragma force_active off

#pragma force_active on
static const char lit_1644[13] = "MCC Enum ...";
static const char lit_1646[35] = "MCCEnumDevices() error\nTerminated\n";
static const char lit_1647[12] = "MCCEnum %d\n";
static const char lit_1648[34] = "\tMCC.NG\tUSB Server\x82\xc6\x82\xcc\x92\xca\x90M\x82\xc9\x8e\xb8\x94s\n";
static const char lit_1649[10] = "\tMCC.OK\t\n";
static const char lit_1650[12] = "MccOpen Ok\n";
static const char lit_1651[13] = "MccOpen Err\n";
static const char lit_1652[10] = "MCC Fail\n";
static const char lit_1653[11] = "TTY Init .";
static const char lit_1663[11] = "FIO Init .";
static const char lit_1665[15] = " Host\x92\xe2\x8e~\x92\x86!\t\n";
static const char lit_1666[10] = " Active\t\n";
static const char lit_1686[20] = "\tUSBAdapter EXI=%d\t";
static const char lit_1697[16] = "MCC PING Recv \n";
static const char lit_1698[18] = "MCC RePING Recv \n";
#pragma force_active off
#ifdef ZOIDS_PORT64
static void mccUserCallBack_vs3(void)
{
    if (usbForce == 0) {
        usbForce = 1;
        puts("[TEA_usbForce_ENABLED] MCC ON");
    } else {
        usbForce = 0;
        puts("[TEA_usbForce_DISABLED] MCC ON");
    }
}
#endif
static void mccUserCallBack(s32 channel, u32 event, u32 value)
{
    u32 data = 0;
    u8 code = 0;
    u32 cmd = 0;
    u16 size = 0;

    if (channel == 2 && event == 0x100) {
        hioMsg = 1;
        data = value & 0xffffff;
        cmd = data >> 12;
        code = cmd;
        size = data & 0xfff;
        switch ((data >> 20) & 0xf) {
        case 0:
            hioSum += code;
            if (hiocontrol == 1) {
                hiocontrolCode = code;
                hioRecvPoint = 0;
            } else {
                hioRecvBuf[hioRecvPoint] = code;
                hioRecvPoint++;
            }
            break;
        case 1:
            hioSize = size;
            hioSum = 0;
            hioBusy = 1;
            if (hioSize == 1) {
                hiocontrol = 1;
            } else {
                hiocontrol = 0;
            }
            break;
        case 2:
            if ((hioSum & 0xfff) != size) {
                hioErrNo = 1;
            } else {
                hioErrNo = 0;
                if (hiocontrol == 1) {
                    TEA_usbmccControlChk(hiocontrolCode);
                } else {
                    hioReady = 1;
                    hioBusy = 0;
                    OSReport("mcc\x83" "f\x81[\x83^\x8e\xf3\x90M\x8fI\x97\xb9\n");
                }
            }
            break;
        case 3:
            hioErrSend = 1;
            break;
        case 4:
            break;
        case 5:
            tea_usbsend.f18 = 0;
            break;
        case 6:
            tea_usbsend.f18 = 1;
            break;
        case 7:
            tea_usbrecv.f10 = 1;
            break;
        case 8:
            if (code == 0) {
                OSReport("XFB BMP\x91\x97\x90M\x97v\x8b\x81\x93\xc1\x8c\xa0\x96\xbd\x97\xdf\x8e\xf3\x90M ADR=%08X\n", size);
                tea_usbrecv.f20 = size;
                tea_usbrecv.f24 = 1;
                g_mail_waiting = 1;
#ifdef ZOIDS_PORT64
                if (PORT_IS_VS3) mccUserCallBack_vs3();
#endif
            }
            break;
        }
    }
}
#undef lit_1730
#define lit_1730 "mcc\x83" "f\x81[\x83^\x8e\xf3\x90M\x8fI\x97\xb9\n"
#undef lit_1731
#define lit_1731 "XFB BMP\x91\x97\x90M\x97v\x8b\x81\x93\xc1\x8c\xa0\x96\xbd\x97\xdf\x8e\xf3\x90M ADR=%08X\n"
void TEA_usbmccControlChk(u8 code)
{
    OSReport("mcc\x83R\x83\x93\x83g\x83\x8d\x81[\x83\x8b\x83R\x81[\x83h\x8e\xf3\x90M\n");
    switch (code) {
    case 1:
        tea_usbsend.flag = 0;
        tea_usbrecv.flag = 1;
        tea_usbrecv.api = 0;
        tea_usbrecv.sub = 0;
        tea_usbrecv.size = 0;
        tea_usbrecv.done = 0;
        OSReport("Recive 1stProc\x8fI\x97\xb9\n");
        hioReady = 0;
        hioBusy = 1;
        break;
    case 0xff:
        usbbufRead(&tea_usbrecv.api, 0, 2);
        usbbufRead(&tea_usbrecv.sub, 2, 2);
        usbbufRead(&tea_usbrecv.size, 4, 4);
        tea_usbrecv.ptr = (u8 *)hioRecvBuf + 8;
        memcpy(tea_usbrecv.data, tea_usbrecv.ptr, 20);
        OSReport(" ApiCodex=%04X SubCode=%04X Size=%8X \n", tea_usbrecv.api, tea_usbrecv.sub, tea_usbrecv.size);
        OSReport(" ApiCoded=%04d SubCode=%04d Size=%8d \n", tea_usbrecv.api, tea_usbrecv.sub, tea_usbrecv.size);
        tea_usbrecv.done = 1;
        OSReport("\x8fI\x97\xb9\x83R\x81[\x83h\x8am\x94" "F\n");
        hioReady = 1;
        hioBusy = 0;
        break;
    }
    code = 0;
}
#undef lit_1739
#define lit_1739 "mcc\x83R\x83\x93\x83g\x83\x8d\x81[\x83\x8b\x83R\x81[\x83h\x8e\xf3\x90M\n"
#undef lit_1740
#define lit_1740 "Recive 1stProc\x8fI\x97\xb9\n"
#undef lit_1741
#define lit_1741 " ApiCodex=%04X SubCode=%04X Size=%8X \n"
#undef lit_1742
#define lit_1742 " ApiCoded=%04d SubCode=%04d Size=%8d \n"
#undef lit_1743
#define lit_1743 "\x8fI\x97\xb9\x83R\x81[\x83h\x8am\x94" "F\n"
#pragma force_active on
static const char lit_1764[29] = "usbSendBuf:\x83X\x83\x8c\x83" "b\x83h\x8d\xec\x90\xac\x95s\x89\xc2\n";
static const char lit_1779[32] = "usbSendBufApi:\x83X\x83\x8c\x83" "b\x83h\x8d\xec\x90\xac\x95s\x89\xc2\n";
static const char lit_1780[37] = "usbSendBufApiLeave:\x83X\x83\x8c\x83" "b\x83h\x8d\xec\x90\xac\x95s\x89\xc2\n";
static const char lit_1837[30] = "XFB BMP\x91\x97\x90M\x97v\x8b\x81\x8e\xf3\x90M ADR=%08X\n";
static const char lit_1839[34] = "NowTime %d/%d/%d %02d:%02d:%02d \n";
static const char lit_1841[16] = "\x8am\x94" "F\x83R\x81[\x83h\x91\x97\x90M\n";
static const char lit_1860[49] = "mccwrite st1 size=%8d \x97]\x82\xe8=%04d adiv=%d rest=%d\n";
static const char lit_1861[23] = "mccwrite err count=%d\n";
static const char lit_1862[13] = "mccwrite ok\n";
static const char lit_1864[14] = "mccwrite End\n";
static const char lit_1867[20] = "mcchiowritemailbox\n";
#pragma force_active off
#pragma readonly_strings off
}
