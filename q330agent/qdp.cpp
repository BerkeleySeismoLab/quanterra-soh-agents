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

//
//  Status for "Gen -GPS Clock"
//  compatibility
//
//
//
static char* get_gps_clock_status(word ps, string31 *result)
{
    string31 s;

    switch (ps)
    {
    case PLS_LOCK:
        strcpy(s, "GPS Locked");
        break;
    case PLS_TRACK:
        strcpy(s, "GPS Tracking");
        break;
    case PLS_HOLD:
        strcpy(s, "GPS Hold");
        break;
    case PLS_OFF:
        strcpy(s, "Pll not enabled");
        break;
    default:
        strcpy(s, "Unknown");
    }
    strcpy((char*) result, s);
    return (char*) result;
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

std::vector<SOHParameter> ProcessStatusResponseType5(
        unsigned char (*buff)[QDP_BUFF_SIZE], int len)
{
    int i;
    unsigned char tmp255[255];
    char cParam[128];
    string63 result64;
    string31 result32;
    char ctmp[64];

    std::vector < SOHParameter > resMap;
    tpinglimits pinginfo;
    pbyte p;

    p = &(*buff)[16];

    loadpinginfo(&p, &pinginfo);

    snprintf(ctmp, sizeof(ctmp) - 1, "%d", pinginfo.tag_id);
    resMap.push_back(SOHParameter("KMI Property Tag", ctmp, true));

    for (int i = 0; i < 4; ++i)
    {
        printf("\n Data Port %d Memory Size:%d", i,
                pinginfo.packetsizes[i]);
        sprintf(cParam, "Data Port %d Memory Size", i + 1);
        resMap.push_back(SOHParameter(cParam, pinginfo.packetsizes[i], true));
    }

    resMap.push_back(
            SOHParameter("Serial Interface 1 Memory Trigger Level",
                    pinginfo.triggers[0], true));
    resMap.push_back(
            SOHParameter("Serial Interface 2 Memory Trigger Level",
                    pinginfo.triggers[1], true));
    resMap.push_back(
            SOHParameter("Ethernet Interface Memory Trigger Level",
                    pinginfo.triggers[3], true));

    sprintf(ctmp, "%X", pinginfo.sys_ver);
    resMap.push_back(
            SOHParameter("System Software Version", pinginfo.sys_ver, true));



    resMap.push_back(
            SOHParameter("Serial Interface 1 Data Port Number",
                    pinginfo.dataport[0], true));
    resMap.push_back(
            SOHParameter("Serial Interface 2 Data Port Number",
                    pinginfo.dataport[1], true));
    resMap.push_back(
            SOHParameter("Ethernet Interface - Data Port Number",
                    pinginfo.dataport[3], true));
    return resMap;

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
            SOHParameter("Gen - Minutes since loss", global.clock_loss, true));
    resMap.push_back(SOHParameter("Gen - VCO", global.cur_vco));
    resMap.push_back(
            SOHParameter("Gen - Overall Clock Quality",
                    (integer) translate_clock(&tclock_def, global.clock_qual,
                            global.clock_loss)));
    resMap.push_back(
            SOHParameter("MonSys - System Voltage", boom.supply * 0.15));
    resMap.push_back(SOHParameter("MonSys - System Temp(C)", boom.sys_temp));
    resMap.push_back(
            SOHParameter("MonSys - GPS Antenna Current(ma)", boom.ant_cur));
    resMap.push_back(SOHParameter("MonSys - Main Current (ma)", boom.main_cur));

    resMap.push_back(
            SOHParameter("MonSys - Seismometer 1 temp (C)", boom.seis1_temp));
    resMap.push_back(
            SOHParameter("MonSys - Seismometer 2 temp (C)", boom.seis2_temp));
    resMap.push_back(
            SOHParameter("MonSys - Slave Processor Timeouts",
                    boom.cal_timeouts));

    resMap.push_back(
            SOHParameter("MonSys - Analog Negative Supply (mv)", boom.amb_neg));
    resMap.push_back(
            SOHParameter("MonSys - Analog Positive Supply (mv)", boom.amb_pos));

    resMap.push_back(SOHParameter("Gen - Acquisition Control", global.aqctrl));
    resMap.push_back(
            SOHParameter("GEN - Analog Voltage Control",
                    global.current_voltage));

    resMap.push_back(SOHParameter("Gen - GPS Clock Quality", gpsstat.fix));
    resMap.push_back(
            SOHParameter("Gen - GPS Clock",
                    get_gps_clock_status(global.clock_qual >> 6, &result32)));

    float sinse_last_good_pps_days = (now() - gpsstat.last_good + 0.5)
            / (24. * 3600.);
    if (sinse_last_good_pps_days < 0.1)
        sinse_last_good_pps_days = 0;
    resMap.push_back(
            SOHParameter("GPS - Time since last good 1 PPS (days)",
                    sinse_last_good_pps_days));
    resMap.push_back(
            SOHParameter("GPS - Number of Satellites Used", gpsstat.sat_used));
    resMap.push_back(
            SOHParameter("GPS - Number of Satellites in View",
                    gpsstat.sat_view));

    resMap.push_back(SOHParameter("GPS - Height", gpsstat.height));
    resMap.push_back(
            SOHParameter("GPS - Latitude",
                    move_decimal_point(gpsstat.lat, -2)));
    resMap.push_back(
            SOHParameter("GPS - Longitude",
                    move_decimal_point(gpsstat.longt, -2)));
    resMap.push_back(SOHParameter("GPS - Fix", gpsstat.fix));
    resMap.push_back(
            SOHParameter("GPS - Power on/off time", (integer) gpsstat.gpstime));
    resMap.push_back(
            SOHParameter("PLL - Current State",
                    lib_pll_state((enum tpll_stat) (global.clock_qual >> 6),
                            &result32)));

    resMap.push_back(SOHParameter("PLL - Time Error", pllstat.time_error));

    resMap.push_back(
            SOHParameter("Drift tolerance", /*(int16 *)&*/
                    (integer) stathdr.drift_tol));

    for (int i = 0; i < 4; ++i)
    {
        loadlogstat(&p, &stat_log);
        char paramName[128];

//           pack_used[i] = stat_log.pack_used;

        sprintf(paramName, "DataPort %d Total Data Packets Sent", i + 1);
        resMap.push_back(SOHParameter(paramName, stat_log.sent, true));

        sprintf(paramName, "DataPort %d Total Fill Packets Sent", i + 1);
        resMap.push_back(SOHParameter(paramName, stat_log.fill, true));

        sprintf(paramName, "DataPort %d Time of last Data Packet Acked", i + 1);
        resMap.push_back(SOHParameter(paramName, stat_log.last_ack, true));

        sprintf(paramName, "DataPort %d Total Packets Re-Sent", i + 1);
        resMap.push_back(SOHParameter(paramName, stat_log.resends, true));

        sprintf(paramName, "DataPort %d Retransmission Timeout (100ms)", i + 1);
        resMap.push_back(SOHParameter(paramName, stat_log.retran, true));

        sprintf(paramName, "DataPort %d Physical Interface", i + 1);
        resMap.push_back(
                SOHParameter(paramName, _getInterfaceName(stat_log.phy_num),
                        true));

        sprintf(paramName, "DataPort %d Bytes of Packet currently used", i + 1);
        resMap.push_back(
                SOHParameter(paramName, stat_log.pack_used,
                        true));
    }

//    for(i = 0; i < 4; ++i)
//    {
//        loadlogstat (&p, &stat_log);
//        printf("\n Port %d stat_log.sent:%ld", i + 1, stat_log.sent);

//        sprintf(cParam, "Data Port %d Memory Size", i+1);
//        resMap.push_back(SOHParameter(cParam, _tfixed.log_sz[i], true));

//    }

    printf("\nofffset: %d", (unsigned long) p - (unsigned long) buff);

    for (i = 0; i < 2; ++i)
    {
        loadserstat(&p, &serstat);
        printf("\n Serial Interface: %d serstat.phy_num:%ld", i + 1,
                serstat.phy_num);
        printf("\n Serial Interface: %d serstat.check:%ld", i + 1,
                serstat.check);
        snprintf(cParam, sizeof(cParam) - 1, "Serial %d - Checksum Errors",
                i + 1);
        resMap.push_back(SOHParameter(cParam, serstat.check, true));
        snprintf(cParam, sizeof(cParam) - 1,
                "Serial %d - Physical Interface Number", i + 1);
        resMap.push_back(SOHParameter(cParam, serstat.phy_num, true));

    }

    loadethstat(&p, &ethstat);

    resMap.push_back(
            SOHParameter("Ethernet - CRC Errors", ethstat.crc_err, true));
    resMap.push_back(
            SOHParameter("Ethernet - Tramitted OK", ethstat.txok, true));
//   resMap.push_back(SOHParameter("Ethernet Interface - Data Port Number", ethstat.phy_num, true));

    for (i = 0; i < 6; ++i)
    {
        snprintf(cParam, sizeof(cParam) - 1, "Mass Position - Channel %d",
                i + 1);
        resMap.push_back(SOHParameter(cParam, boom.booms[i]));
    }

    resMap.push_back(
            SOHParameter("GEN - AC OK Input",
                    (global.misc_inp & 1 ? "On" : "Off"), true));
    resMap.push_back(
            SOHParameter("GEN - Input 1", (global.misc_inp & 2 ? "On" : "Off"),
                    true));
    resMap.push_back(
            SOHParameter("GEN - Input 2", (global.misc_inp & 4 ? "On" : "Off"),
                    true));
    resMap.push_back(
            SOHParameter("GEN - Data Sequence Number", global.data_seq, true));
    resMap.push_back(
            SOHParameter("GEN - Current Data Seq Number", global.cur_sequence,
                    true));

    resMap.push_back(SOHParameter("System Temp (C)", boom.sys_temp));
    resMap.push_back(
            SOHParameter("Days since last reboot",
                    SecondsSince2000ToDays(stathdr.last_reboot)));
    long S11200 = 946684800;
    resMap.push_back(
            SOHParameter("Time of last reboot",
                    jul_string(stathdr.last_reboot, cTmp), true));

    resMap.push_back(
            SOHParameter("MonSys - GPS Antenna Curent (ma)", boom.ant_cur));
    return resMap;
}

std::vector<SOHParameter> LoadSOHData(const char *server, int port)
{
    std::vector<SOHParameter> sohVector;
    unsigned char buff[QDP_BUFF_SIZE];
    int nLen = LoadQDPStatusData(server, port, 4, &buff);

    if(nLen<=0) return sohVector;
    printf("\n LoadQDPStatusData Len:%d", nLen);
    sohVector = ProcessStatusResponseType5(&buff, nLen);


    
    nLen = LoadQDPStatusData(server, port, 2, &buff);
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
