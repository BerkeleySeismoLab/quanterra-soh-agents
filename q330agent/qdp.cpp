extern "C"
{
#define pascal_h
#include "libclient.h"
#include "libmsgs.h"
#include "libsupport.h"
#include "q330cvrt.h"
#include "libsample.h"
#include "libcvrt.h"
}

#include <stdio.h>
#include <memory.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <vector>
#include <utility>
#include <string>

#include "sohparameter.h"

#define QDP_BUFF_SIZE  600

static const char* _getInterfaceName(word phy_num)
{
    static const char ser1[] = "Serial 1";
    static const char ser2[] = "Serial 2";
    static const char ser3[] = "Serial 3";
    static const char ethr[] = "Ethernet";
    static const char none[] = "None";

    switch (phy_num)
    {
    case PP_SER1:
        return ser1;
    case PP_SER2:
        return ser2;
    case PP_SER3:
        return ser3;
    case PP_ETH:
        return ethr;
    }
    return none;
}

double SecondsSince2000ToDays(long n2000)
{
    struct tm t =
    { 0 };
    t.tm_year = 100;
    t.tm_mon = 0;
    t.tm_mday = 1;
    t.tm_hour = 0;
    t.tm_min = 0;
    t.tm_sec = 0;
    time_t timeSinceEpoch = timegm(&t) + n2000;

    return (time(NULL) - timeSinceEpoch) / (24. * 3600.);
}

double SecondsSince1970(long n2000)
{
    struct tm t =
    { 0 };
    t.tm_year = 100;
    t.tm_mon = 0;
    t.tm_mday = 1;
    t.tm_hour = 0;
    t.tm_min = 0;
    t.tm_sec = 0;
    time_t timeSinceEpoch = timegm(&t) + n2000;

    return timeSinceEpoch;
}


static std::string move_decimal_point(std::string s, int n)
{
    if (n == 0)
        return s;
    int nPos = s.find(".");
    if (nPos == std::string::npos)
        return s;
    s.insert(nPos + n, ".");
    if (n > 0)
    {
        s = s.erase(nPos, 1);
    }
    else
    {
        s = s.erase(nPos + 1, 1);
    }

    return s;
}

const int16_t uint2int(uint16_t u16)
{

    return *(int16_t*) &u16;

}

const char* GetChargingPhaseName(int nChargingPhase)
{
    const char *pwrph[] =
    { "Not Charging", "Bulk", "Absorption", "Float", "Equalization", "" };
    return pwrph[nChargingPhase];
}

void gcrcinit(longint *crctable)
{
    integer count, bits;
    longint tdata, accum;

    for (count = 0; count <= 255; count++)
    {
        tdata = (longint) count << 24;
        accum = 0;
        for (bits = 1; bits <= 8; bits++)
        {
            if ((tdata ^ accum) < 0)
                accum = (accum << 1) ^ CRC_POLYNOMIAL;
            else
                accum = (accum << 1);
            tdata = tdata << 1;
        }
        crctable[count] = accum;
    }
}

longint gcrccalc(longint *crctable, unsigned char *p, longint len)
{
    longint crc;
    integer temp;

    crc = 0;
    while (len > 0)
    {
        temp = ((crc >> 24) ^ *p++) & 255;
        crc = (crc << 8) ^ crctable[temp];
        len--;
    }
    return crc;
}

typedef struct
{ /* ping header (first 2 words) */
    word ping_type;
    word ping_opt; /* id or user message number */
    longword status_request_bitmap;
} ping_status_request;

typedef struct
{
    word Acquisition_Control;
    word Minutes_Since_Loss;
    word Clock_Quality;
    word Analog_Voltage_Control_Value;
    longword Seconds_Offset;
    longword Usec_Offset;
    longword Total_Time_in_Seconds;
    longword Power_On_Time_in_Seconds;
    longword Time_of_Last_Re_Sync;
    longword Total_Number_of_Re_Syncs;
    word GPS_Status;
    word Sensor_Control_Bitmap;
    word Data_Sequence_Number;
    word Status_Inputs;
    word Calibrator_Status;
    word Current_VCO;
    word PLL_Running_if_set;
    word Misc_Inputs;
    longword Current_Data_Sequence_Number;
} Global_Status;

typedef struct
{
    word Type;
    word User_Message_Number;
    word Drift_Tolerance;
    word User_Message_Count;
    longword Time_of_Last_Reboot;
    longword Spare1;
    longword Spare2;
    longword Status_Bitmap;
} Status_Response;

static int LoadQDPStatusData(const char *server, int port, int nType,
        unsigned char (*buff)[QDP_BUFF_SIZE])
{
    int cpath;
    int socket_desc;
    struct sockaddr_in server_addr, client_addr;
    struct sockaddr_in csockin, csockout;
    unsigned char qdp_message[20] =
    { 0 }, client_message[2000] =
    { 0 };
    int err;
    int nPos = 0;
    unsigned char tmp255[255];
    crc_table_type crctable;
    int i, j, k;
    int nRequestLength = 0;

    if (nType != 2 && nType != 4)
        return -1;

    memset(buff, 0, QDP_BUFF_SIZE);

    tqdp *pqdp = (tqdp*) &qdp_message;
    ping_status_request *pss = (ping_status_request*) &qdp_message[12];

    pss->ping_type = (htons((word) nType));
    pss->ping_opt = ((word) 0);

    if (nType == 2)
    {
        pss->status_request_bitmap = (htonl((longword) 0x7F2B)); // 0x80F2B
    }

    if (nType == 2)
        pqdp->datalength = htons((word) 8);
    else
        pqdp->datalength = htons((word) 4);

    pqdp->command = C1_PING;

    pqdp->version = 2;

    if (nType == 2)
        nRequestLength = 20;
    else
        nRequestLength = 16;

    gcrcinit(&crctable);
    longint crc = gcrccalc(&crctable, (unsigned char*) &qdp_message[4],
            nRequestLength - 4);

    printf("\n CRC: %d", crc);

    pqdp->crc = htonl(crc);

    memset(&csockout, 0, sizeof(struct sockaddr));
    csockout.sin_family = AF_INET;
    csockout.sin_port = htons(port);
    csockout.sin_addr.s_addr = inet_addr(server);
    socklen_t client_struct_length = sizeof(csockout);

    // Create UDP socket:
    cpath = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    err = sendto(cpath, qdp_message, nRequestLength, 0,
            (const sockaddr*) &csockout, sizeof(struct sockaddr));

    printf("\n sendto: %d\n", err);

    printf("Listening for incoming messages...\n\n");

    struct timeval tv;
    tv.tv_sec = 3;
    tv.tv_usec = 0;
    if (setsockopt(cpath, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
    {
        printf("\n setsockopt error ");
        close(cpath);
        return -1;
    }

    ssize_t lngth = 0;

    if ((lngth = recvfrom(cpath, *buff, sizeof(*buff), 0,
            (struct sockaddr*) &csockin, &client_struct_length)) < 0)
    {
        printf("\nNo response from Q330");
        close(cpath);
        return -1;
    }

    close(cpath);

    if ((nType == 2) && (lngth < 300))
    {
        printf("\nERROR: Received not enough data: %d", lngth);
        return -1;
    }

    printf("Received message from IP: %s and port: %i\n",
            inet_ntoa(csockin.sin_addr), ntohs(csockin.sin_port));

    printf("Msg from client: %d\n", lngth);
    for (int i = 0; i < lngth; ++i)
    {
        printf("0x%0X, ", (*buff)[i]);
    }

    pqdp = (tqdp*) (*buff);

    word datalength = ntohs(pqdp->datalength);
    printf("\n crc: %d", ntohl(pqdp->crc));
    printf("\n datalength: %d\n", datalength);
    printf("\n command: %X\n", pqdp->command);

    if (pqdp->command != C1_PING)
    {
        printf("\nERROR: Wrong response code");
        return -1;
    }

    crc = gcrccalc(crctable, (unsigned char*) &(*buff)[4], 8 + datalength);
    printf("\n CRC: %d\n", crc);

    if (ntohl(pqdp->crc) == crc)
    {
        return lngth;
    }
    else
    {
        printf("\nERROR: CRC doesn't match");
        return -1;
    }

}


void loadpinginfo_(pbyte *p, tpinglimits *pinginfo)
{
    word w;

    pinginfo->version = loadword(p);
    pinginfo->flags = loadword(p);
    pinginfo->tag_id = loadlongword(p);
#ifdef ENDIAN_LITTLE
  pinginfo->serialnum[1] = loadlongword (p) ;
  pinginfo->serialnum[0] = loadlongword (p) ;
#else
    pinginfo->serialnum[0] = loadlongword(p);
    pinginfo->serialnum[1] = loadlongword(p);
#endif
    for (w = LP_TEL1; w <= LP_TEL4; w++)
        pinginfo->packetsizes[w] = loadlongword(p);
    for (w = PP_SER1; w <= PP_ETH; w++)
        pinginfo->triggers[w] = loadlongword(p);
    for (w = PP_SER1; w <= PP_ETH; w++)
        pinginfo->advflags[w] = loadword(p);
    for (w = PP_SER1; w <= PP_ETH; w++)
        pinginfo->dataport[w] = loadword(p);
    pinginfo->calibration_errors = loadword(p);
    pinginfo->sys_ver = loadword(p);
}


std::vector<SOHParameter> ProcessStatusResponseType3(
        unsigned char (*buff)[QDP_BUFF_SIZE], int len)
{
    int i;
    unsigned char tmp255[255];
    char cParam[128], cTmp[129];
    string63 result64;
    string31 result32;

    tstat_global global =
    { 0 };
    tstat_gps gpsstat =
    { 0 };
    tstat_boom boom =
    { 0 };
    tstat_pll pllstat =
    { 0 };
    tstat_log stat_log =
    { 0 };
    tstat_serial serstat =
    { 0 };
    tstat_ether ethstat =
    { 0 };
    std::vector < SOHParameter > resMap;
    tpingstathdr stathdr =
    { 0 };
    tclock tclock_def = default_clock;

    pbyte p;

    printf("\n->%X", ntohl(*(longword*) &(*buff)[32]));

    p = &(*buff)[16];
    loadpingstathdr(&p, &stathdr);


    p = &(*buff)[sizeof(Status_Response) + 12];

    loadglobalstat(&p, &global);
    loadgpsstat(&p, &gpsstat);
    loadboomstat(&p, &boom, FALSE);
    loadpllstat(&p, &pllstat);

    printf("\nGPS_Time_String: %s", gpsstat.time);
    printf("\nGPS_Latitude_String: %s", gpsstat.lat);
    printf("\nGPS_Longitude_String: %s", gpsstat.longt);
    printf("\nNumber_of_Satellites_in_View: %d", gpsstat.sat_view);
    printf("\nGPS_Date_String: %s", gpsstat.date);
    printf("\nfix: %s", gpsstat.fix);
    printf("\n last_good: %d", gpsstat.last_good);
    printf("\n Overall Clock Quality : %d",
            (integer) translate_clock(&tclock_def, global.clock_qual,
                    global.clock_loss));


    resMap.push_back(
            SOHParameter("Clock Quality",
                    (integer) translate_clock(&tclock_def, global.clock_qual,
                            global.clock_loss)));
    resMap.push_back(
            SOHParameter("System Voltage", boom.supply * 0.15));
    resMap.push_back(SOHParameter("System Temp(C)", boom.sys_temp));

    for (i = 0; i < 6; ++i)
    {
        snprintf(cParam, sizeof(cParam) - 1, "Mass Position - Channel %d",
                i + 1);
        resMap.push_back(SOHParameter(cParam, boom.booms[i]));
    }

    resMap.push_back(
            SOHParameter("Time of last reboot",
                    SecondsSince1970(stathdr.last_reboot)));

    printf("Time of last reboot: %s %lf",
    jul_string(stathdr.last_reboot, cTmp), SecondsSince1970(stathdr.last_reboot));

    return resMap;
}

std::vector<SOHParameter> LoadSOHData(const char *server, int port)
{
    std::vector<SOHParameter> sohVector;
    unsigned char buff[QDP_BUFF_SIZE];

    
    int nLen = LoadQDPStatusData(server, port, 2, &buff);
    printf("\n LoadQDPStatusData Len:%d", nLen);
    if(nLen>0)
    {
        std::vector<SOHParameter> sohVector3 = ProcessStatusResponseType3(&buff, nLen);
        sohVector.insert(sohVector.end(), sohVector3.begin(), sohVector3.end());
    }



  for(int j = 0; j < sohVector.size(); ++j)
    {
        if (sohVector[j].getDataType()==SOHParameter::LONG)
        {
            printf("\n %s %d", sohVector[j].getName(), sohVector[j].getLong());
        }   
        else if (sohVector[j].getDataType()==SOHParameter::DOUBLE)
        {
           printf("\n %s %f", sohVector[j].getName(), sohVector[j].getDouble());
        }
        else
        {
          printf("\n %s: %s", sohVector[j].getName(), sohVector[j].getString());
        }
   }
  
  return sohVector;
}
