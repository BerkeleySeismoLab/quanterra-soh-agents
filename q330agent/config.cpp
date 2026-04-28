#include <map>
#include <string>
#include <fstream>
#include <vector>
#include <string.h>
#include "util.h"

std::map<std::string, std::string> LoadCongiFile(const char *fname)
{   
    char buff[128];
    std::map<std::string, std::string> resultMap;

    std::ifstream file(fname);
    if (file.is_open()) 
    {
        std::string line;
        while (std::getline(file, line)) 
        {
             //printf("%s", line.c_str());
             strncpy(buff, line.c_str(), sizeof(buff)-1);
             util_removeCommentAndControlChars(buff, sizeof(buff)-1);
             std::vector<std::string> v = util_split(buff, ' '); 
             if(v.size()<2) continue;
             v[0] = utilStrToupper(v[0]);
             resultMap[v[0]]=v[1];
        }
    file.close();
    }
    else
    {
        fprintf( stderr, "\nConfig file '%s' not found\n", fname );
    }

    return resultMap;

}
