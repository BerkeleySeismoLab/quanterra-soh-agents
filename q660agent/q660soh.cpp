#define SECT_SEED
#define SECT_SINF
#define SECT_ACCL
extern "C" {
#define pascal_h
#include <platform.h>
#include <xmlseed.h>
#include <xmlcfg.h>
#include <libstrucs.h>
#include <libclient.h>
#include <libmsgs.h>
#include <libstrucs.h>
#include <libsupport.h>
#include <libverbose.h>
};

#include <iostream>
#include <unistd.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fnmatch.h>
#include <time.h>
#include <map>
#include "q660soh.h"
#include "util.h"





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
        if ( state1 == state)
        {
            return true;
        }
        printf("\n State: %d", state1);
        string63 state_name;
        lib_get_statestr(state1, (pchar)&state_name);

        printf("\n %s", state_name);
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

        printf("\n error:%d state:%d seconds since received status: %d", errcode, state1, pReTopStat->status_latency);
        if ( state1 == state)
        {   
            return true;
        }
        sleep(1);
    }
    return false;
}



    void file_callback (pointer p)
    {
//   
//   printf("\n file_callback \n");
    }

    void msg_callback(pointer p) 
    {
        tmsg_call *msg = (tmsg_call *) p;
        string95 msgText;
        char dataTime[32];

        lib_get_msg(msg->code, (pchar)&msgText);
        std::cout << "LOG {" << msg->code << "} " << msgText << " " << msg->suffix << std::endl;

    }



std::vector<SOHParameter>  PrintQ660SOH(Q660_INFO &q660_info)
{

   const tgstats GPWRS = {"Off", "Off due to PLL lock", "Off due to time limit",
   "Off by command", "Off due to a fault", "On automatically", "On by command",
   "Coldstart"} ;
   const tgstats GFIXS = {"Off, unknown fix", "Off, no fix", "Off, last fix was 1D",
   "Off, last fix was 2D", "Off, last fix was 3D", "On, no fix", "On, unknown fix",
   "On, 1D fix", "On, 2D fix", "On, 3D fix"} ;
   const tgstats PSTATS = {"Off", "Hold", "Tracking", "Locked"} ;

   char dataTime[128];

   std::vector<SOHParameter> resMap;

   tcontext      stationContext   = {0};
   tpar_register registrationInfo = {0};
   tpar_create   creationInfo     = {0};
   tfile_owner   fowner;

   tpar_create tc = {0};
   char *tail;
   string63 result64;
   string31 result34;

    printf("\n%s", q660_info.m_stationID.c_str());
    printf("\n %s \n", q660_info.m_serialNumber.c_str());
    uint64_t llserial = strtoull(q660_info.m_serialNumber.c_str(), &tail, 16);
    memcpy(&creationInfo.q660id_serial, &llserial, 8);


    strcpy(creationInfo.q660id_station, q660_info.m_stationID.c_str());




    strcpy(registrationInfo.q660id_address, q660_info.m_updAddr.c_str());
    registrationInfo.q660id_baseport = q660_info.m_basePort;
    strcpy(registrationInfo.q660id_pass, q660_info.m_password.c_str());
    registrationInfo.opt_start = 0;


    creationInfo.opt_minifilter   = OMF_ALL; //  OMF_ALL;
    creationInfo.opt_aminifilter  = OMF_ALL;
    creationInfo.amini_exponent   = 0;
    creationInfo.amini_512highest = 1000;
    creationInfo.mini_embed       = 0;
    creationInfo.mini_separate    = 0;
    creationInfo.mini_firchain    = NULL;
    creationInfo.call_minidata    = NULL;
    creationInfo.call_aminidata   = NULL;
    creationInfo.resp_err         = LIBERR_NOERR;
    creationInfo.call_state       = NULL;
    creationInfo.call_messages    = NULL;
    creationInfo.call_secdata     = NULL;
    creationInfo.call_lowlatency  = NULL;
    creationInfo.opt_verbose      = 3;
    creationInfo.q660id_priority  = 1;

    fowner.call_fileacc = file_callback;    
    creationInfo.file_owner = &fowner;

    strcpy(creationInfo.host_software, "AAA");
    strcpy(creationInfo.host_ident, "AAA");

    creationInfo.call_messages = msg_callback;
    tliberr errcode;

    lib_create_context(&stationContext, &creationInfo);



    printf("\n **0** \n");

   if(creationInfo.resp_err != LIBERR_NOERR)
    {
        printf("\n creationInfo.resp_err: %d", creationInfo.resp_err);
        return resMap;
    }
    printf("\n lib_create_context");

    if((errcode = lib_register(stationContext, &registrationInfo)) != LIBERR_NOERR)
    {
        printf("\n error code: %d", errcode);
        return resMap;
    }
    printf("\n lib_register");


    topstat retopstat;

    if(_WaitForState(LIBSTATE_RUNWAIT, stationContext, 15, &retopstat))
    {
        tliberr errcode;

//
    

//




        lib_change_state(stationContext, LIBSTATE_RUN, LIBERR_NOERR);
//        sleep(3);
//        lib_get_state (stationContext, &errcode, &retopstat);
//
//
//
          while(retopstat.status_latency==INVALID_LATENCY)
          {
              sleep(1);
              lib_get_state (stationContext, &errcode, &retopstat);
          }
//       sleep(5);

//       if(_WaitForState(LIBSTATE_RUN, stationContext, 5, &retopstat))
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



        resMap.push_back(SOHParameter("Current Q660 UDP Port", retopstat.current_port, true));

        printf("\n seconds since received status: %d", retopstat.status_latency);
        resMap.push_back(SOHParameter("Days since last reboot", SecondsSince2000ToDays(retopstat.station_reboot)));
        printf("\n time of last reboot: %f", SecondsSince2000ToDays(retopstat.station_reboot));
        printf("\n station: %s",  retopstat.station_name);
        printf("\n sys_temp: %f", retopstat.sys_temp*0.1);
        resMap.push_back(SOHParameter("System Temp (C)", retopstat.sys_temp*0.1));
        printf("\n pwr_volt: %f", retopstat.pwr_volt);
        printf("\n clock_qual: %d", retopstat.clock_qual);
        printf("\n gps_age: %d", retopstat.gps_age);
//        printf("\n gps_stat: %s", lib_gps_state(retopstat.gps_stat, &result));
        printf("\n Mass position: ");
        for(int i = 0; i<6; ++i)
        {
            printf(" %d) %f ", i+1, retopstat.mass_pos[i]*0.001);
        }

        char paramName[128], cTmp[128];
         
        for(int i = 0; i<6; ++i)
        {
            snprintf(paramName, sizeof(paramName)-1, "Mass Position - Channel %d", i+1);
            resMap.push_back( SOHParameter(paramName, retopstat.mass_pos[i]* 0.001));
        }

        tstat_sm stat_sm;
        lib_get_status (stationContext, ST_SM,   &stat_sm);


        tstat_gps stat_gps;
        lib_get_status (stationContext, ST_GPS,   &stat_gps);

//        snprintf (paramName, sizeof(paramName)-1, "Number of Satellites Used: %d", (integer)stat_gps.sat_used) ;
        resMap.push_back( SOHParameter("Number of Satellites Used", stat_gps.sat_used));
        resMap.push_back( SOHParameter("Number of Satellites in View", stat_gps.sat_view));
        resMap.push_back( SOHParameter("Number of Satellites", stat_gps.sat_count));
        resMap.push_back( SOHParameter("GPS Power On/Off Time in Seconds", stat_gps.gpstime));

        tstat_pll stat_pll;
        lib_get_status (stationContext, ST_PLL,   &stat_pll);


        tstat_logger stat_logger;
        lib_get_status (stationContext, ST_LS,   &stat_logger);
        resMap.push_back( SOHParameter("Minutes Since Baler was Activated", stat_logger.baler_time));

        tsysinfo  sinfo;
        tseed     sseed;

        lib_get_sysinfo (stationContext, &sinfo, &sseed);
        resMap.push_back( SOHParameter("Configuration Name", sseed.cfgname, true));
        resMap.push_back( SOHParameter("Station Time", jul_string(stat_sm.sec_offset, dataTime), true));
        
        resMap.push_back( SOHParameter("Clock Type", sinfo.clk_typ, true));
        resMap.push_back( SOHParameter("Clock Serial Number", sinfo.clock_serial, true));
        resMap.push_back( SOHParameter("Clock Version", sinfo.clock_ver, true));
        resMap.push_back( SOHParameter("Front End Version", sinfo.fe_ver, true));
        resMap.push_back( SOHParameter("Back End Version", sinfo.be_ver, true));
        resMap.push_back( SOHParameter("System Supervisor Version", sinfo.ss_ver, true));
        resMap.push_back( SOHParameter("PLD Versions", sinfo.pld_ver, true));
        resMap.push_back( SOHParameter("Sensor A Type", sinfo.sa_type, true));
        resMap.push_back( SOHParameter("Sensor B Type", sinfo.sb_type, true));
        resMap.push_back( SOHParameter("Time of Last FE Boot", sinfo.last_rb, true));
        resMap.push_back( SOHParameter("Total Number of FE Boots", sinfo.reboots, true));
        char dataTime[128];
        resMap.push_back( SOHParameter("Time of Last BE Boot", jul_string(sinfo.beboot, (char *) (&dataTime)), true));
        resMap.push_back( SOHParameter("Time of Last SS Boot", jul_string(sinfo.ssboot, (char *) (&dataTime)), true));
        resMap.push_back( SOHParameter("Total Hours", stat_sm.total_time/3600., true));
        resMap.push_back( SOHParameter("Power On Hours", stat_sm.power_time/3600., true));
        resMap.push_back( SOHParameter("Time of Last Re-Sync", jul_string(stat_sm.last_resync, (char *) (&dataTime)), true));
        resMap.push_back( SOHParameter("Clock Quality", stat_sm.clock_qual));
        resMap.push_back( SOHParameter("Clock Phase", stat_sm.usec_offset));
        resMap.push_back( SOHParameter("Input Voltage", stat_sm.input_volts * 0.002));
        resMap.push_back( SOHParameter("System Current", stat_sm.sys_cur));
        resMap.push_back( SOHParameter("Antenna Current", stat_sm.ant_cur));
        resMap.push_back( SOHParameter("Antenna Voltage", stat_sm.ant_volts * 0.002));
        resMap.push_back( SOHParameter("Sensor A Current", stat_sm.sensor_cur[0] * 0.1));
        resMap.push_back( SOHParameter("Sensor B Current", stat_sm.sensor_cur[1] * 0.1));
        resMap.push_back( SOHParameter("Packet Buffer Used", stat_sm.pkt_buf));
        resMap.push_back( SOHParameter("General Purpose Input 1", stat_sm.gpio1, true));
        resMap.push_back( SOHParameter("General Purpose Input 2", stat_sm.gpio2, true));

        const char *pOn  = "On";
        const char *pOff = "Off";
        const char *p    = NULL;

        if (stat_sm.flags && SMF_OPTO)
        {
            p = pOn;
        }
        else
        {
            p = pOff;
        }
        resMap.push_back( SOHParameter("General Purpose Output", p, true));
        resMap.push_back( SOHParameter("GPS Power State", GPWRS[stat_sm.gps_pwr], true));
        resMap.push_back( SOHParameter("GPS Fix Status", GFIXS[stat_sm.gps_pwr], true));

        resMap.push_back( SOHParameter("GPS Latitude",  stat_sm.latitude, true));
        resMap.push_back( SOHParameter("GPS Longitude", stat_sm.longitude, true));
        resMap.push_back( SOHParameter("GPS Elevation",  lib_round(stat_sm.elevation), true));


        resMap.push_back( SOHParameter("GPS Checksum Errors",  lib_round(stat_gps.check_errors), true));
        resMap.push_back( SOHParameter("PLL State",  PSTATS[stat_sm.pll_status], true));


        resMap.push_back( SOHParameter("Best VCO",  stat_pll.best_vco ));
        resMap.push_back( SOHParameter("Seconds Since Track or Lock", stat_pll.ticks_track_lock / 1000.0));
        resMap.push_back( SOHParameter("VCO Control", stat_pll.cur_vco));
        resMap.push_back( SOHParameter("Time Error", stat_pll.time_error));

        resMap.push_back( SOHParameter("Last Power On", jul_string(stat_logger.last_on, dataTime), true)); 

        resMap.push_back( SOHParameter("Number of Power-ups",     stat_logger.powerups, true));
        resMap.push_back( SOHParameter("Number of Timeouts",      stat_logger.timeouts, true));
        resMap.push_back( SOHParameter("Minutes since Activated", stat_logger.baler_time, true));
      }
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


/*    for(int j = 1; j < resMap.size(); ++j)
    {
        if (resMap[j].getDataType()==SOHParameter::LONG)
        {
            printf("\n %s %d", resMap[j].getName(), resMap[j].getLong());
        }
        else if (resMap[j].getDataType()==SOHParameter::DOUBLE)
        {
           printf("\n %s %f", resMap[j].getName(), resMap[j].getDouble());
        }
        else
        {
          printf("\n %s: %s", resMap[j].getName(), resMap[j].getString());
        }

    }*/


   return resMap;
}
