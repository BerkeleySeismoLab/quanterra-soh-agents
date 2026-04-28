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
#include <thread>
#include <set>
#include "q330_info.h"
#include "q330soh.h"
#include "stationthread.h"

bool LoadQ330Info(const char *pIniFullPath, Q330_INFO &info)
{

    bool q330servFlag = false;
 
    std::ifstream infile;

    infile.open(pIniFullPath,  std::ios_base::in);
    if (infile.is_open() == false) return false;

    std::string line;
    std::vector<std::string> sv;
    while (std::getline(infile, line))
    {
        if(line.length()<5) continue;

        if(line.find("station")!=std::string::npos)
        {
            sv = util_split(line, '=');
            info.m_stationID = util_trim(sv[1].c_str());
            continue;
        }



        if(q330servFlag==false)
        {
//            printf("\n%s", line.c_str());
            if(line.find("[q330serv]")!=std::string::npos)
            {
                q330servFlag = true;
                printf("\nTrue");
            }
            continue;
        }
//printf("\n%s", line.c_str());
        sv = util_split(line, '=');
//printf("\n %ld\n", sv.size());
        if(sv[0].find("serialnumber")!=std::string::npos)
        {
            info.m_serialNumber = util_trim(sv[1].c_str());
            continue;
        }

        if(sv[0].find("udpaddr")!=std::string::npos)
        {
            info.m_updAddr = sv[1];
            continue;
        }

        if(sv[0].find("authcode")!=std::string::npos)
        {
            info.m_auth = util_trim(sv[1].c_str());
            continue;
        }

        if(sv[0].find("baseport")!=std::string::npos)
        {
            info.m_basePort = atoi(sv[1].c_str());
            continue;
        }


    }
//    printf("\n Done\n");
    infile.close();

    if( q330servFlag )
    {
        printf("\n serial number: %s", info.m_serialNumber.c_str());
        printf("\n udp addr: %s", info.m_updAddr.c_str());
        printf("\n base port: %d", info.m_basePort);
        printf("\n authcode : %s", info.m_auth.c_str());
        printf("\n station : %s", info.m_stationID.c_str());
    }


    return q330servFlag;

}
std::string GetStaNet(const char *fname)
{
    std::string s(fname), result;
    s = utilStrToupper(s);
    auto tmp_array = util_split(s, '.');
    if(tmp_array.size()<2) return result;
    return tmp_array[0]+"."+tmp_array[1];
}


bool checkStringEndingWith(const char *str, const char *ending)
{
    int nStrLen       = strlen(str);
    int nEndingLen    = strlen(ending);
    if( nStrLen == 0 || nEndingLen == 0) return false;
    if (nStrLen < nEndingLen) return false;
    if (strcmp(str + nStrLen - nEndingLen, ending)==0) return true;
    return false;
}

std::vector<Q330_INFO> LoadAllStationIniInfo(const char *pStationIniPath)
{
   DIR *d, *dsub;
   struct dirent *dir, *dirsub;
   char path[PATH_MAX];
   std::string staName;
   std::set<std::string> station_set;
   std::vector<Q330_INFO> sRet;

   strcpy(path, pStationIniPath);
   d = opendir(pStationIniPath);
   if (d) {
    while ((dirsub = readdir(d)) != NULL) 
    {
          if(checkStringEndingWith(dirsub->d_name, ".com1"))
          {
              char ini_path[PATH_MAX];
              Q330_INFO info;
              strcpy(ini_path, pStationIniPath);
              strcat(ini_path, "/");
              strcat(ini_path, dirsub->d_name);
              printf("\n%s\n", ini_path);
              if (LoadQ330Info(ini_path, info))
              {
                  if( station_set.find(info.m_stationName)==station_set.end())
                  {
	              info.m_stationName = GetStaNet(dirsub->d_name);
                      sRet.push_back(info);
                      station_set.insert(info.m_stationName);
                  }
              }
          }	    
    }
    closedir(d);
  }

    return sRet;
}




int main(int argc, char **argv)
{
   PGconn * conn =  NULL;

   if ( argc < 2 )
   {
       printf("Usage: %s <config file name> ", argv[0]);
       return -1;
   }


   std::map<std::string, std::string> configMap = LoadCongiFile(argv[1]);

   if ( configMap.find("STATION-FOLDER")==configMap.end() )
   {
       fprintf(stderr, "\nError: STATION-FOLDER is not set; exiting!");
       return -1;
   }


   if ( configMap.find("DB")==configMap.end() )
   {
       fprintf(stderr, "\nError: DB is not set; exiting!");
       return -1;
   }


   if ( configMap.find("DBUSER")==configMap.end() )
   {
       fprintf(stderr, "\nError: DBUSER is not set; exiting!");
       return -1;
   }



   if ( configMap.find("DBPASSWORD")==configMap.end() )
   {
       fprintf(stderr, "\nError: DBPASSWORD is not set; exiting!");
       return -1;
   }


   if ( configMap.find("DBSERVER")==configMap.end() )
   {
       fprintf(stderr, "\nError: DBSERVER is not set; exiting!");
       return -1;
   }

   std::vector<Q330_INFO> vQ330Info = LoadAllStationIniInfo(configMap["STATION-FOLDER"].c_str());


   int i = 0, j = 0;
   int nTh = 0;
   std::vector<std::thread> threads(10);   
   int nSta = vQ330Info.size();


   for(i = 0; i < nSta; ++i)
   {
	   printf("\n|%d|  %s", i, vQ330Info[i].m_stationID.c_str());
   }

//   nSta = 1;

   for(i = 0; i < nSta; )
   {
       nTh = 0;
       for (j = 0; j < 10; ++j)
       {
           if(j+i>=nSta) break;
           threads[j] = std::thread(stationThread, configMap, vQ330Info[i+j]);
           ++nTh;
       }

       for (j = 0; j < nTh; ++j)
       {
             printf("\n------------------------> :%s %s", vQ330Info[i+j].m_stationID.c_str(), vQ330Info[i+j].m_stationName.c_str());
             threads[j].join();
       }
      
       if(j+i>=nSta) break;

       i += nTh; 
   }

   return 0;

//   for(auto &i:vQ330Info)
//   {
//        std::vector<SOHParameter> sohVector =   PrintQ330SOH(i);
//        double tm;

//        if ( sohVector.size()==0 ) continue;
//        std::string sta = sohVector[0].getString();
//        tm = time(NULL);
//    for(int j = 1; j < sohVector.size(); ++j)
//    {
//        if (sohVector[j].getDataType()==SOHParameter::LONG)
//        {
//            printf("\n %s %d", sohVector[j].getName(), sohVector[j].getLong());
//        }
//        else if (sohVector[j].getDataType()==SOHParameter::DOUBLE)
//        {
//           printf("\n %s %f", sohVector[j].getName(), sohVector[j].getDouble());
//        }
//        else
//        {
//          printf("\n %s: %s", sohVector[j].getName(), sohVector[j].getString());
//        }

//        write_to_db(conn, 
//                    idMap,
//                    sta,
//                    sohVector[j],
//                    tm);
//
//    }
//   }


//    close_soh_db(conn);

    return 0;
}
