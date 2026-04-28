//
//  Class to store various 
//  data type like string, integer,double
//  It helps to make maps containg 
//  various data
//

#pragma once
#include <string>

class AnyType {
public:
    enum DATA_TYPE{
          STRING,
          LONG,
          DOUBLE
        };
    AnyType();
    AnyType(std::string s);
    AnyType(const char *ps);
    AnyType(int n);
    AnyType(long n);
    AnyType(double d);
    DATA_TYPE getDataType();
    const char * getString();
    long getLong();
    double getDouble();


protected:
    std::string m_string;
    long m_long;
    double m_double;
    enum DATA_TYPE m_datatype;
};
