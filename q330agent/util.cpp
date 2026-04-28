/*
 * util.cpp
 *
 *  Created on: Jul 31, 2021
 *      Author: aakimov
 */

#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

void util_buffToUpper(char *s, int len)
{
    char *p = s;
    int i;

    for (i = 0; i < len; ++i)
        p[i] = toupper(p[i]);

}
void util_buffToLower(char *s, int len)
{
    char *p = s;
    int i;

    for (i = 0; i < len; ++i)
        p[i] = tolower(p[i]);

}

void util_time2slinktime(double t, char *slinkTimeString)
{
    struct tm ttm;
    long lt = (long) t;
    ttm = *gmtime(&lt);

    sprintf(slinkTimeString, "%d,%d,%d,%d,%d,%d", ttm.tm_year + 1900,
            ttm.tm_mon + 1, ttm.tm_mday, ttm.tm_hour, ttm.tm_min, ttm.tm_sec);

}

void util_time2string(double t, char *str)
{
    struct tm ttm;
    long lt = (long) t;
    ttm = *gmtime(&lt);

    sprintf(str, "%d-%d-%d %d:%d:%d", ttm.tm_year + 1900,
            ttm.tm_mon + 1, ttm.tm_mday, ttm.tm_hour, ttm.tm_min, ttm.tm_sec);

}




void utilEtoh(double t, int *year, int *month, int *day, int *hour, int *min,
        int *sec, int *ms)
{
    struct tm ttm;
    long lt = (long) t;
    ttm = *gmtime(&lt);

    *year = ttm.tm_year + 1900;
    *month = ttm.tm_mon + 1;
    *day = ttm.tm_mday;
    *hour = ttm.tm_hour;
    *min = ttm.tm_min;
    *sec = ttm.tm_sec;
    *ms = (int) (floor((lt - lt) * 1000));
}

std::vector<std::string> util_split(const std::string str, char delim)
{
    std::vector<std::string> result;
    std::istringstream ss
    { str };
    std::string token;
    while (std::getline(ss, token, delim))
    {
        if (!token.empty())
        {
            result.push_back(token);
        }
    }
    return result;
}

void util_removeCommentAndControlChars(char *buff, int nSz)
{
    for (int i = 0; i < nSz; ++i)
    {
        if (buff[i] == 0)
            break;
        if (buff[i] == '#')
        {
            buff[i] = 0;
            return;
        }
        if (buff[i] == '\n' || buff[i] == '\r' || buff[i] == '\t')
        {
            buff[i] = ' ';
            return;
        }

    }
}

std::string utilStrToupper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::toupper(c); } // correct
                  );
    return s;
}

bool util_FileExists (const std::string name) {
  struct stat buffer;
  return (stat (name.c_str(), &buffer) == 0);
}

std::string util_trim(const char * src)
{
  if (src==0)
        return "";
  if (src[0]==0)
    return "";

  size_t i = 0;
  size_t j = strlen(src) - 1;

  while (i < j && isspace(src[i]))
    i++;

  while (j > i && isspace(src[j]))
    j--;

  return std::string(src, i, j-i+1 );
}

double util_getCurrentTime()
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    double t = ts.tv_sec + ts.tv_nsec/1000000000.;
    return t;
}

bool util_isNumber(std::string str)
{
    double d = 0;

    try {
        d = std::stod(str);
    } catch (std::invalid_argument) {
        return false;
    } catch (std::out_of_range) {
        return false;
    }
    return true;
}

