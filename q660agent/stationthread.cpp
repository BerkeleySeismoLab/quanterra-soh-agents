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

#include "q660_info.h"
#include "q660soh.h"

void stationThread(std::map<std::string, std::string> configMap, 
                   Q660_INFO Q660Info)
{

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

        for (auto const& i : idMap)
        {
                    printf("\n %s %ld", i.first.c_str(), i.second);
        }


    std::vector<SOHParameter> sohVector =   PrintQ660SOH(Q660Info);
    double tm;

    if ( sohVector.size()==0 )
    {
        
        close_soh_db(conn);
        return;
    }
    std::string sta = sohVector[0].getString();
    tm = time(NULL);

    for(int j = 1; j < sohVector.size(); ++j)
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

        write_to_db(conn,
                    idMap,
                    sta,
                    sohVector[j],
                    tm);

    }





    close_soh_db(conn);


}
