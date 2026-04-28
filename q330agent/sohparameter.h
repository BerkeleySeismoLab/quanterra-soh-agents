//
//  Class to store various 
//  data type like string, integer,double
//  It helps to make sdt::vector containg 
//  various data
//

#pragma once
#include <string>

class SOHParameter {
public:
    enum DATA_TYPE{
          STRING,
          LONG,
          DOUBLE
        };
    SOHParameter();
    SOHParameter(const char *name, std::string s, bool update = false);
    SOHParameter(const char *name, const char *ps, bool update = false);
    SOHParameter(const char *name, int n, bool update = false);
    SOHParameter(const char *name, long n, bool update = false);
    SOHParameter(const char *name, double d, bool update = false);
    SOHParameter(const char *name, unsigned int n, bool update = false);
    DATA_TYPE getDataType();
    const char * getString();
    long getLong();
    double getDouble();
    bool getUpdate();
    const char * getName();


protected:
    std::string m_string;
    long m_long;
    double m_double;
    std::string m_name;
    enum DATA_TYPE m_datatype;
    bool m_update; // if true update existing data 
                   // Otherwise, insert new record
};
