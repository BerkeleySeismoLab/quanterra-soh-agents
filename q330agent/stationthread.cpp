#include <unistd.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fnmatch.h>
#include "util.h"
#include "database.h"
#include "config.h"
#include <dirent.h>
#include <string.h>
#include <vector>
#include <iostream>
#include <fstream>

#include "q330_info.h"
#include "qdp.h"

#include <chrono>

static bool PingStation(const Q330_INFO &Q330Info)
{
    std::string sPing = "ping -c2 -W1 " + Q330Info.m_updAddr;
    int rc = system(sPing.c_str());
    if(rc>=0) return true;
    return false;
}


void stationThread(std::map<std::string, std::string> configMap, 
                   Q330_INFO Q330Info)
{
//    if(PingStation(Q330Info)==false)
//    {
//        printf("\n Ping failed:%s", Q330Info.m_updAddr.c_str());
//        return;
//    }    

    PGconn * conn =  NULL;

    std::map<std::string, std::pair<long, bool>>  idMap;
    std::string dbserver, db, dbuser, dbpassword;

    dbserver   = configMap[std::string("DBSERVER")];
    db         = configMap["DB"];
    dbuser     = configMap["DBUSER"];
    dbpassword = configMap["DBPASSWORD"];

    conn = open_soh_db(dbserver, db, dbuser, dbpassword);
    printf("\n conn %ld", conn);
    idMap = LoadIdMap(conn);
//    close_soh_db(conn);

//        for (auto const& i : idMap)
//        {
//                    printf("\n %s %ld", i.first.c_str(), i.second);
//        }

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<SOHParameter> sohVector = LoadSOHData(Q330Info.m_updAddr.c_str(), Q330Info.m_basePort+4);
    double tm;

    auto stop = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start);
    printf("\nPrintQ330SOH : %s Size: %d :%d\n", Q330Info.m_stationName.c_str(), (int)sohVector.size(), duration.count());



    if ( sohVector.size()<1 )
    {
//        std::string sta = sohVector[0].getString();
        printf("\n No data from %s (%s)", Q330Info.m_stationName.c_str(), Q330Info.m_updAddr.c_str());        
        close_soh_db(conn);
        return;
    }
    std::string sta = Q330Info.m_stationName;
    if(sta.length()==0)
    {
	printf("\n No station");
        close_soh_db(conn);
        return;
	    
    }
    tm = time(NULL);
    printf("\n Q330Info.m_stationName %s", Q330Info.m_stationName.c_str());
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
        auto start = std::chrono::high_resolution_clock::now();
        write_to_db(conn,
                    idMap,
                    sta,
                    sohVector[j],
                    tm);
        auto stop = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start);
        printf("\nDURATION : %s :%f\n", sta.c_str(), duration.count()/1000.);
    }





    close_soh_db(conn);


}
