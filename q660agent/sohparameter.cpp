#include "sohparameter.h"

    SOHParameter::SOHParameter()
    {
        m_datatype = STRING;
        m_update   = false;
    }

    SOHParameter::SOHParameter(const char *name, std::string s, bool update)
    {
        m_datatype = STRING;
        m_string   = s;
        m_name     = name;
        m_update   = update;
    }

   SOHParameter::SOHParameter(const char *name, const char *ps, bool update)
    {
        m_datatype = STRING;
        m_string   = ps;
        m_name     = name;
        m_update   = update;
    }

    SOHParameter::SOHParameter(const char *name, int n, bool update)
    {
        m_datatype = LONG;
        m_long     = n;
        m_name     = name;
        m_update   = update;
    }


    SOHParameter::SOHParameter(const char *name, unsigned int n, bool update)
    {
        m_datatype = LONG;
        m_long     = n;
        m_name     = name;
        m_update   = update;
    }



    SOHParameter::SOHParameter(const char *name, long n, bool update)
    {
        m_datatype = LONG;
        m_long     = n;
        m_name     = name;
        m_update   = update;
    }

    SOHParameter::SOHParameter(const char *name, double d, bool update)
    {
        m_datatype = DOUBLE;
        m_double   = d;
        m_name     = name;
        m_update   = update;
    }

    SOHParameter::DATA_TYPE SOHParameter::getDataType()
    {
        return m_datatype;
    }
    
    const char * SOHParameter::getString()
    {
       return m_string.c_str();
    }

    long SOHParameter::getLong()
    {
       return m_long;
    }

   double SOHParameter::getDouble()
    {
       return m_double;
    }

const char * SOHParameter::getName()
{
    return m_name.c_str();
}

bool SOHParameter::getUpdate()
{
    return m_update;
}

