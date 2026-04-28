extern "C" {
#define pascal_h
#include "libclient.h"
#include "libmsgs.h"
#include "libsupport.h"
}


#include <unistd.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fnmatch.h>
#include <time.h>
#include "q330soh.h"
#include "util.h"



volatile tlibstate currentLibState = LIBSTATE_IDLE;


static std::string move_decimal_point(std::string s, int n)
{
    if (n==0) return s;
    int nPos = s.find(".");
    if ( nPos == std::string::npos) return s;
    s.insert(nPos+n, ".");
    if(n > 0)
    {
            s = s.erase(nPos,1);
    }
    else
    {
            s = s.erase(nPos+1,1);
    }

    return s;
}



double SecondsSince2000ToDays(long n2000)
{
    struct tm t = {0};  
    t.tm_year = 100; 
    t.tm_mon = 0;
    t.tm_mday = 1;
    t.tm_hour = 0;
    t.tm_min =  0;
    t.tm_sec =  0;
    time_t timeSinceEpoch = timegm(&t) + n2000;
    
    return (time(NULL)-timeSinceEpoch)/(24.*3600.);
}

static bool _WaitForState(tlibstate state, tcontext stationContext, int nTimeOut)
{
    int i = 0;
    tliberr errcode;
    tlibstate state1;
    topstat reTopStat;

    for(i = 0; i < nTimeOut; ++i)
    {
        memset(&reTopStat, 0, sizeof(topstat)); 
        state1 = lib_get_state (stationContext, &errcode, &reTopStat);
        printf("\n State: %d current_port:%d ", state1, reTopStat.current_port);
        string63 state_name;
        lib_get_statestr(state1, &state_name);

        printf("\n %s", state_name);


        if ( state1 == state)
        {
            return true;
        }



        sleep(1);
    }
    return false;
}


static bool _WaitForState(tlibstate state, tcontext stationContext, int nTimeOut, topstat *pReTopStat)
{
    int i = 0;
    tliberr errcode;
    tlibstate state1;

    for(i = 0; i < nTimeOut; ++i)
    {
        memset(pReTopStat, 0, sizeof(topstat)); 
        state1 = lib_get_state (stationContext, &errcode, pReTopStat);

        printf("\n State: %d", state1);
        string63 state_name;
        lib_get_statestr(state1, &state_name);

        printf("\n %s", state_name);

        if ( state1 == state)
        {   
            return true;
        }
        sleep(1);
    }
    return false;
}


/***********************************************************************
 *  * msg_callback:
 *   *      Receive archival miniseed data packets from lib330.
 *    ***********************************************************************/
void msg_callback(pointer p) {
    tmsg_call *msg = (tmsg_call *) p;
    string95 msgText;
    char dataTime[32];

    lib_get_msg(msg->code, &msgText);
    printf("\n LOG { %d } %s ", msg->code, msgText);


}

/***********************************************************************
 * state_callback:
 *       Receive archival miniseed data packets from lib330.
 ************************************************************************/
void state_callback(pointer p) {
    tstate_call *state = (tstate_call *) p;
    string95 msgText;
    string63 state_name;

    printf("\n state_callback:");
        if (state->state_type== ST_STATE)
        {
//            lib_get_statestr(state->info, &state_name);
            printf(" STATE: %ld", state->info);
        }


        if (state->state_type== ST_STATUS)
        {
            printf(" STATUS: ");
        }


        if (state->state_type== ST_PING)
        {
            printf(" PING: %ld", state->info);
        }


}




std::vector<SOHParameter>  PrintQ330SOH(Q330_INFO &q330_info)
{
   std::vector<SOHParameter> resMap;

   tcontext      stationContext   = {0};
   tpar_register registrationInfo = {0};
   tpar_create   creationInfo     = {0};
   tstat_boom    statBoom = {0};

   tpar_create tc = {0};
   char *tail;
   char serialNumber[] = "033500C51951F880";
   char station_id[]   = "AONC";
   char authcode[]     = "0";
   char udpaddr[]      = "172.18.91.11";
   char result[64];
   string63 result64;
   string31 result34;

   printf("\n%s", q330_info.m_stationID.c_str());

  uint64_t llserial = strtoull(q330_info.m_serialNumber.c_str(), &tail, 16);
    memcpy(creationInfo.q330id_serial, &llserial, 8);

    printf("\n %lX", llserial);

    creationInfo.q330id_dataport = LP_TEL2;

    strcpy(creationInfo.q330id_station, q330_info.m_stationID.c_str());


    uint64_t llauthcode = strtoull(q330_info.m_auth.c_str(), &tail, 16);
    memcpy(registrationInfo.q330id_auth, &llauthcode, 8);


    strcpy(registrationInfo.q330id_address, q330_info.m_updAddr.c_str());
    registrationInfo.q330id_baseport = q330_info.m_basePort;


    creationInfo.opt_zoneadjust   = 1;
    creationInfo.opt_secfilter    = OSF_ALL; //OSF_1HZ;
    creationInfo.opt_minifilter   = OMF_ALL; //  OMF_ALL;
    creationInfo.opt_aminifilter  = OMF_ALL;
    creationInfo.amini_exponent   = 0;
    creationInfo.amini_512highest = 0;
    creationInfo.mini_embed       = 0;
    creationInfo.mini_separate    = 1;
    creationInfo.mini_firchain    = NULL;
    creationInfo.call_minidata    = NULL;
    creationInfo.call_aminidata   = NULL;
    creationInfo.resp_err         = LIBERR_NOERR;
    creationInfo.call_state       = state_callback;
    creationInfo.call_messages    = msg_callback;
    creationInfo.call_secdata     = NULL;
    creationInfo.call_lowlatency  = NULL;
    creationInfo.opt_verbose      = VERB_SDUMP | VERB_REGMSG | VERB_LOGEXTRA | VERB_AUXMSG | VERB_PACKET;

    strcpy(creationInfo.host_software, "Q330Agent");

    registrationInfo.host_mode =   HOST_ETH;
    strcpy(registrationInfo.host_interface, "");
    registrationInfo.host_mincmdretry = 5;
    registrationInfo.host_maxcmdretry = 10;


    tliberr errcode;

    lib_create_context(&stationContext, &creationInfo);

   if(creationInfo.resp_err != LIBERR_NOERR)
    {
        printf("\n creationInfo.resp_err: %d", creationInfo.resp_err);
        return resMap;
    }
    printf("\n lib_create_context");

    if((errcode = lib_unregistered_ping(stationContext, &registrationInfo)) != LIBERR_NOERR)
    {
        printf("\n error code: %d", errcode);
        return resMap;
    }
    printf("\n lib_register");


    topstat retopstat;

    sleep(1);


//    lib_change_state (stationContext, LIBSTATE_RUNWAIT, LIBERR_NOERR) ;
//
//    tpingreq pingreq = {0} ; /* for sending ping */
//    lib_ping_request (stationContext, &pingreq) ; /* registered ping */

    lib_request_status(stationContext, SRB_GLB,  3);
    lib_request_status(stationContext, SRB_GST,  3);
    lib_request_status(stationContext, SRB_BOOM, 3);


    sleep(12);

    if(_WaitForState( LIBSTATE_IDLE/*LIBSTATE_RUNWAIT*/, stationContext, 90, &retopstat))
    {
        std::vector<std::string> v = util_split(retopstat.station_name, '-');

        // Station should be always first
        if( v.size()==2)
        {
            resMap.push_back(SOHParameter("Station", v[1]+"."+v[0]));
        }
        else
        {
            resMap.push_back(SOHParameter("Station", retopstat.station_name));
        }

        resMap.push_back(SOHParameter("Days since last reboot", SecondsSince2000ToDays(retopstat.station_reboot)));
        printf("\n time of last reboot: %f", SecondsSince2000ToDays(retopstat.station_reboot));
        printf("\n station: %s",  retopstat.station_name);
        printf("\n sys_temp: %d", retopstat.sys_temp);
        resMap.push_back(SOHParameter("System Temp (C)", retopstat.sys_temp));
        printf("\n pwr_volt: %f", retopstat.pwr_volt);
        printf("\n clock_qual: %d", retopstat.clock_qual);
        printf("\n gps_age: %d", retopstat.gps_age);
        printf("\n gps_stat: %s", lib_gps_state(retopstat.gps_stat, &result));
        printf("\n Mass position: ");
        for(int i = 0; i<6; ++i)
        {
            printf(" %d) %d ", i+1, retopstat.mass_pos[i]);
        }

        char paramName[128], cTmp[128];
         
        for(int i = 0; i<6; ++i)
        {
            snprintf(paramName, sizeof(paramName)-1, "Mass Position - Channel %d", i+1);
            resMap.push_back( SOHParameter(paramName, retopstat.mass_pos[i]));
        }


        tstat_gps gps;
        if (lib_get_status (stationContext, SRB_GST, &gps)==LIBERR_NOSTAT)
        {
            printf("ERROR: lib_get_status (stationContext, SRB_GST, &gps)");
        }
        printf("\n last_good: %d", gps.last_good);
        
        tstat_global globalStat;
        lib_get_status (stationContext, SRB_GLB, &globalStat);
        printf("\n VCO: %d", globalStat.cur_vco);
        printf("\n clock_loss: %d", globalStat.clock_loss);

        lib_get_status (stationContext, SRB_BOOM, &statBoom);

        tglobal global;
        lib_get_config(stationContext, CRB_GLOB, &global); 
        
        tstat_ether etherStat;
        lib_get_status(stationContext, SRB_ETH, &etherStat);

        tstat_log stat_log;
        tlog      tlog_;

        lib_get_config(stationContext, CRB_LOG, &tlog_); 


        resMap.push_back(SOHParameter("Gen - Minutes since loss", globalStat.clock_loss, true));
        resMap.push_back(SOHParameter("Gen - VCO", globalStat.cur_vco));
        resMap.push_back(SOHParameter("Gen - Overall Clock Quality", retopstat.clock_qual));
        resMap.push_back(SOHParameter("MonSys - System Voltage", retopstat.pwr_volt));
        resMap.push_back(SOHParameter("MonSys - System Temp(C)", retopstat.sys_temp));
        resMap.push_back(SOHParameter("MonSys - GPS Antenna Current(ma)", statBoom.ant_cur));


        resMap.push_back(SOHParameter("Gen - Acquisition Control", globalStat.aqctrl));
        resMap.push_back(SOHParameter("GEN - Analog Voltage Control", globalStat.current_voltage));

        resMap.push_back(SOHParameter("Gen - GPS Clock Quality", lib_gps_fix(retopstat.gps_fix, &result64)));
        resMap.push_back(SOHParameter("Gen - GPS Clock", lib_gps_state(retopstat.gps_stat, &result64)));


        resMap.push_back(SOHParameter("GPS - Number of Satellites Used", gps.sat_used));
        resMap.push_back(SOHParameter("GPS - Number of Satellites in View", gps.sat_view));

        resMap.push_back(SOHParameter("GPS - Height", gps.height));
        resMap.push_back(SOHParameter("GPS - Latitude", move_decimal_point(gps.lat, -2)));
        resMap.push_back(SOHParameter("GPS - Longitude", move_decimal_point(gps.longt, -2)));
        resMap.push_back(SOHParameter("GPS - Fix", gps.fix));
        resMap.push_back(SOHParameter("GPS - Power on/off time", (integer)gps.gpstime));
        resMap.push_back(SOHParameter("PLL - Current State", lib_pll_state(retopstat.pll_stat, &result34)));

        resMap.push_back(SOHParameter("Drift tolerance", global.drift_tol));
        resMap.push_back(SOHParameter("Ethernet - CRC Errors", etherStat.crc_err, true));
        resMap.push_back(SOHParameter("Ethernet - Tramitted OK", etherStat.txok, true));
        resMap.push_back(SOHParameter("Ethernet Interface - Data Port Number", etherStat.phy_num, true));

        // TODO: Find Ethernet Interface Memory Trigger Level
        resMap.push_back(SOHParameter("Ethernet Interface Memory Trigger Level", 0, true)); 
        resMap.push_back(SOHParameter("GEN - AC OK Input", (globalStat.misc_inp & 1 ? "On":"Off"), true));
        resMap.push_back(SOHParameter("GEN - Input 1", (globalStat.misc_inp & 2 ? "On":"Off"), true));
        resMap.push_back(SOHParameter("GEN - Input 2", (globalStat.misc_inp & 4 ? "On":"Off"), true));

        resMap.push_back(SOHParameter("GEN - Data Sequence Number", globalStat.data_seq, true)); 
        resMap.push_back(SOHParameter("GEN - Current Data Seq Number", globalStat.cur_sequence, true)); 
      

        char ctmp[128];
        util_time2string(globalStat.last_resync, ctmp);
        jul_string( globalStat.last_resync, ctmp);
        resMap.push_back(SOHParameter("GEN - Time of last resync", ctmp, true));

        resMap.push_back(SOHParameter("GEN - Total Resyncs", globalStat.resyncs, true));

        resMap.push_back(SOHParameter("GPS - Date", gps.date, true));
        resMap.push_back(SOHParameter("GPS - Time", gps.time, true));

        resMap.push_back(SOHParameter("GPS - Time since last good 1 PPS (days)", gps.last_good, true));
       
        resMap.push_back(SOHParameter("MonSys - Analog Negative Supply (mv)", statBoom.amb_neg)); 
        resMap.push_back(SOHParameter("MonSys - Analog Positive Supply (mv)", statBoom.amb_pos));

        resMap.push_back(SOHParameter("MonSys - GPS Antenna Curent (ma)", statBoom.ant_cur));

        resMap.push_back(SOHParameter("MonSys - Main Current (ma)", statBoom.main_cur));

        resMap.push_back(SOHParameter("MonSys - Seismometer 1 temp (C)", statBoom.seis1_temp));
        resMap.push_back(SOHParameter("MonSys - Seismometer 2 temp (C)", statBoom.seis2_temp));


        // TODO: Find Slave Processor Timeouts
        resMap.push_back(SOHParameter("MonSys - Slave Processor Timeouts", 0));


        tstat_pll stat_pll ;
        lib_get_status(stationContext, SRB_PLL, &stat_pll);

        switch ( stat_pll.state) {
            case PLL_HOLD :
                strcpy(ctmp, "Hold") ;
                break ;
            case PLL_TRACK :
                strcpy(ctmp, "Track") ;
                break ;
            case PLL_LOCK :
                strcpy(ctmp, "Lock") ;
                break ;
            default :
                strcpy(ctmp, "Unknown") ;
        }

        resMap.push_back(SOHParameter("PLL - Current State", ctmp));

        resMap.push_back(SOHParameter("PLL - Time Error", stat_pll.time_error));

        tfixed _tfixed;
        lib_get_config(stationContext, CRB_FIX, &_tfixed);
        resMap.push_back(SOHParameter("Time of last reboot", jul_string(_tfixed.last_reboot, ctmp), true));

        sprintf(ctmp, "%d", _tfixed.sys_ver);
        resMap.push_back(SOHParameter("System Software Version", ctmp, true));


        tstat_serial _stat_serial[2];
        lib_get_status(stationContext, SRB_SER1, &_stat_serial[0]);
        lib_get_status(stationContext, SRB_SER2, &_stat_serial[1]);

        resMap.push_back(SOHParameter("Serial 1 - Checksum Errors", _stat_serial[0].check, true));
        resMap.push_back(SOHParameter("Serial 1 - Physical Interface Number", _stat_serial[0].phy_num, true));

        resMap.push_back(SOHParameter("Serial 2 - Checksum Errors", _stat_serial[1].check, true));
        resMap.push_back(SOHParameter("Serial 2 - Physical Interface Number", _stat_serial[1].phy_num, true));

       long srb_log[] = {SRB_LOG1, SRB_LOG2, SRB_LOG3, SRB_LOG1};
       long n_srb_log = sizeof(srb_log)/sizeof(long);
       longword pack_used[4] = {0};
 
       for(int i=0; i<n_srb_log; ++i)
       {
           char paramName[128];
           lib_get_config(stationContext, srb_log[i], &stat_log);

           pack_used[i] = stat_log.pack_used;

           sprintf(paramName, 
                   "DataPort %d Total Data Packets Sent",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.sent, true)); 



         sprintf(paramName,
                   "DataPort %d Total Fill Packets Sent",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.fill, true)); 


        sprintf(paramName,
                   "DataPort %d Time of last Data Packet Acked",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.last_ack, true));



        sprintf(paramName,
                   "DataPort %d Total Packets Re-Sent",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.resends, true));


        sprintf(paramName,
                   "DataPort %d Retransmission Timeout (100ms)",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.retran, true));



      sprintf(paramName,
                   "DataPort %d Physical Interface",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.phy_num, true));


      sprintf(paramName,
                   "DataPort %d Bytes of Packet currently used",
                    i+1);
           resMap.push_back(SOHParameter(paramName, stat_log.pack_used, true));      

       }

       resMap.push_back(SOHParameter("KMI Property Tag", _tfixed.property_tag, true));

       for(int i=0; i < LP_TEL4 - LP_TEL1 + 1; ++i)
       {
           sprintf(paramName, "Data Port %d Memory Size", i+1);
           resMap.push_back(SOHParameter(paramName, _tfixed.log_sz[i], true));


//           float f =  _tfixed.log_sz[i];
//           if ( f > 0 )
//           {
//               int perc =(integer) pack_used[i];//*100./f+0.3;
               
//               sprintf(paramName, "Data Port %d Buffer in use (%)", i+1);
//               resMap.push_back(SOHParameter(paramName, perc, true));
//           }
       }


       sprintf(paramName, "Data Port %d Buffer in use (%)", tlog_.lport);
       resMap.push_back(SOHParameter(paramName, tlog_.perc, true));

    }
    else
    {
       printf("\n Timeout");
    }


    lib_change_state(stationContext, LIBSTATE_IDLE, LIBERR_NOERR);
    _WaitForState(LIBSTATE_IDLE, stationContext, 10);

    lib_change_state(stationContext, LIBSTATE_TERM, LIBERR_CLOSED);
    _WaitForState(LIBSTATE_TERM, stationContext, 10);
                    
    errcode = lib_destroy_context(&stationContext);

    printf("\n lib_destroy_context error code: %d", errcode);
    printf("\n");


   return resMap;
}
