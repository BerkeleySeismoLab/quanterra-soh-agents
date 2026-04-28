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
#include "q660_info.h"
#include "q660soh.h"
#include "stationthread.h"

bool LoadQ660Info(const char *pIniFullPath, Q660_INFO &info)
{

    bool q660servFlag = false;
 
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
            info.m_stationID = sv[1];
            continue;
        }



        if(q660servFlag==false)
        {
//            printf("\n%s", line.c_str());
            if(line.find("[q8serv]")!=std::string::npos)
            {
                q660servFlag = true;
                printf("\nTrue");
            }
            continue;
        }
//printf("\n%s", line.c_str());
        sv = util_split(line, '=');
//printf("\n %ld\n", sv.size());
        if(sv[0].find("serialnumber")!=std::string::npos)
        {
            info.m_serialNumber = sv[1];
            continue;
        }

        if(sv[0].find("udpaddr")!=std::string::npos)
        {
            info.m_updAddr = sv[1];
            continue;
        }


        if(sv[0].find("password")!=std::string::npos)
        {
            info.m_password = sv[1];
            continue;
        }


//        if(sv[0].find("authcode")!=std::string::npos)
//        {
//            info.m_auth = sv[1];
//            continue;
//        }

        if(sv[0].find("baseport")!=std::string::npos)
        {
            info.m_basePort = atoi(sv[1].c_str());
            continue;
        }


    }
//    printf("\n Done\n");
    infile.close();

    if( q660servFlag )
    {
        printf("\n serial number: %s", info.m_serialNumber.c_str());
        printf("\n udp addr: %s", info.m_updAddr.c_str());
        printf("\n base port: %d", info.m_basePort);
//        printf("\n authcode : %s", info.m_auth.c_str());
        printf("\n station : %s", info.m_stationID.c_str());
    }


    return q660servFlag;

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
std::vector<Q660_INFO> LoadAllStationIniInfo(const char *pStationIniPath)
{
   DIR *d, *dsub;
   struct dirent *dir, *dirsub;
   char path[PATH_MAX];

   std::vector<Q660_INFO> sRet;
   std::set<std::string> station_set;

   strcpy(path, pStationIniPath);
   d = opendir(pStationIniPath);
   if (d) {
      while( (dirsub = readdir(d))!=NULL)
      {
	  if( checkStringEndingWith(dirsub->d_name, ".com1") )
          {
              char ini_path[PATH_MAX];
              Q660_INFO info;
              strcpy(ini_path, pStationIniPath);
              strcat(ini_path, "/");
	      strcat(ini_path, dirsub->d_name);
              printf("\n%s\n", ini_path);
              if (LoadQ660Info(ini_path, info))
              {
		  if( station_set.find(info.m_stationID)==station_set.end())
	          {
                      sRet.push_back(info);
		      station_set.insert(info.m_stationID);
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

   std::vector<Q660_INFO> vQ660Info = LoadAllStationIniInfo(configMap["STATION-FOLDER"].c_str());



//   auto a = std::thread(stationThread, configMap, vQ660Info[0]);
//   a.join();
//   for(int ii=0; ii<vQ660Info.size(); ++ii)
//   std::vector<SOHParameter> sohVector =   PrintQ660SOH(vQ660Info[ii]);
//   return 0;

   int i = 0, j = 0;
   int nTh = 0;
   std::vector<std::thread> threads(10);   
   int nSta = vQ660Info.size();


   for(i = 0; i < nSta; )
   {
       nTh = 0;
       for (j = 0; j < 10; ++j)
       {
           if(j+i>=nSta) break;
           threads[j] = std::thread(stationThread, configMap, vQ660Info[i+j]);
           ++nTh;
       }

       for (j = 0; j < nTh; ++j)
       {
             printf("\n :%s", vQ660Info[i+j].m_stationID.c_str());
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
