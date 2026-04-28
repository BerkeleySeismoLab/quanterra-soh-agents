/*
 * util.h
 *
 *  Created on: Jul 31, 2021
 *      Author: aakimov
 */

#ifndef UTIL_H_
#define UTIL_H_

#include <vector>
#include <string>

std::string utilStrToupper(std::string s);
void util_buffToUpper(char *s, int len);
void util_buffToLower(char *s, int len);
void util_time2slinktime(double t, char *slinkTimeString);
std::vector<std::string> util_split(const std::string str, char delim);
void utilEtoh(double t, int *year, int *month, int *day, int *hour, int *min , int *sec, int *ms);
void util_removeCommentAndControlChars(char *buff, int nSz);
bool util_FileExists(const std::string name);
std::string util_trim(const char * src);
double util_getCurrentTime();
bool util_isNumber(std::string str);
void util_time2string(double t, char *str);
#endif /* UTIL_H_ */
