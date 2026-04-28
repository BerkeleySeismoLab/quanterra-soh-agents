#pragma once
#include <string>

typedef struct
{
    std::string m_stationName;
    std::string m_serialNumber;
    std::string m_stationID;
    std::string m_auth;
    std::string m_updAddr;
    int  m_basePort;
}
Q330_INFO;

