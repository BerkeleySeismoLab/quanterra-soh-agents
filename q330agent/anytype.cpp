#include "anytype.h"

    AnyType::AnyType()
    {
        m_datatype = STRING;
    }

    AnyType::AnyType(std::string s)
    {
        m_datatype = STRING;
        m_string   = s;
    }

   AnyType::AnyType(const char *ps)
    {
        m_datatype = STRING;
        m_string   = ps;
    }

    AnyType::AnyType(int n)
    {
        m_datatype = LONG;
        m_long   = n;
    }
    AnyType::AnyType(long n)
    {
        m_datatype = LONG;
        m_long   = n;
    }
    AnyType::AnyType(double d)
    {
        m_datatype = DOUBLE;
        m_double   = d;
    }

    AnyType::DATA_TYPE AnyType::getDataType()
    {
        return m_datatype;
    }
    
    const char * AnyType::getString()
    {
       return m_string.c_str();
    }

    long AnyType::getLong()
    {
       return m_long;
    }

   double AnyType::getDouble()
    {
       return m_double;
    }
