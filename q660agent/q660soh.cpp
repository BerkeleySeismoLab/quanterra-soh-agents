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


double SecondsSince1970(long n2000)
{
    struct tm t =
    { 0 };
    t.tm_year = 116;
    t.tm_mon = 0;
    t.tm_mday = 1;
    t.tm_hour = 0;
    t.tm_min = 0;
    t.tm_sec = 0;
    time_t timeSinceEpoch = timegm(&t) + n2000;

    return timeSinceEpoch;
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

        lib_get_msg(msg->code, (pchar)&msgText);
        std::cout << "LOG {" << msg->code << "} " << msgText << " " << msg->suffix << std::endl;

    }



std::vector<SOHParameter>  PrintQ660SOH(Q660_INFO &q660_info)
{


   char cTmp[128] = {0};
   std::vector<SOHParameter> resMap;

   tcontext      stationContext   = {0};
   tpar_register registrationInfo = {0};
   tpar_create   creationInfo     = {0};
   tfile_owner   fowner;

   char *tail;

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


//      System Temperature
        printf("\n sys_temp: %f", retopstat.sys_temp*0.1);
        resMap.push_back(SOHParameter("System Temp (C)", retopstat.sys_temp*0.1));


//
//      Mass positions
        printf("\n Mass position: ");
        for(int i = 0; i<6; ++i)
        {
            printf(" %d) %f ", i+1, retopstat.mass_pos[i]*0.001);
        }

        char paramName[128];
         
        for(int i = 0; i<6; ++i)
        {
            snprintf(paramName, sizeof(paramName)-1, "Mass Position - Channel %d", i+1);
            resMap.push_back( SOHParameter(paramName, retopstat.mass_pos[i]* 0.001));
        }

        tstat_sm stat_sm;
        lib_get_status (stationContext, ST_SM,   &stat_sm);



        tsysinfo  sinfo;
        tseed     sseed;

        lib_get_sysinfo (stationContext, &sinfo, &sseed);

//      Time of last reboot
        printf("Time of last reboot: %s %lf",
        jul_string(retopstat.station_reboot, cTmp), SecondsSince1970(retopstat.station_reboot));	
        resMap.push_back( SOHParameter("Time of last reboot", SecondsSince1970(retopstat.station_reboot)));


//      Clock quality
        printf("\nClock Quality %d%%", stat_sm.clock_qual);
        resMap.push_back( SOHParameter("Clock Quality", stat_sm.clock_qual));



//      Input voltage
        printf("\nInput Voltage: %.1f", stat_sm.input_volts * 0.002);
        resMap.push_back( SOHParameter("Input Voltage", stat_sm.input_volts * 0.002));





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
