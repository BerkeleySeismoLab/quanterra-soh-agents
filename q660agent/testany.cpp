#include <map>
#include <string>
#include <stdio.h>

class AnyType {
public:
    enum DATA_TYPE{
          STRING,
          LONG,
          DOUBLE
        };
    AnyType()
    {
        m_datatype = STRING;
    }

    AnyType(std::string s)
    {
        m_datatype = STRING;
        m_string   = s;
    }

   AnyType(const char *ps)
    {
        m_datatype = STRING;
        m_string   = ps;
    }

    AnyType(int n)
    {
        m_datatype = LONG;
        m_long   = n;
    }
    AnyType(long n)
    {
        m_datatype = LONG;
        m_long   = n;
    }
    AnyType(double d)
    {
        m_datatype = DOUBLE;
        m_double   = d;
    }

    DATA_TYPE getDataType()
    {
        return m_datatype;
    }
    std::string getStdString()
    {
       return m_string; 
    }

    const char * getString()
    {
       return m_string.c_str();
    }

    long getLong()
    {
       return m_long;
    }

   double getDouble()
    {
       return m_double;
    }


protected:
    std::string m_string;
    long m_long;
    double m_double;
    enum DATA_TYPE m_datatype;
};

int main()
{
    std::map<std::string, AnyType> soh_map;
    soh_map["1"] = AnyType((long)1);   
    soh_map["2"] = AnyType((long)2);
    soh_map["3"] = AnyType((long)3);

    

    for( auto &i: soh_map)
    {
        printf("\n %s %d %d", i.first.c_str(), i.second.getDataType(), i.second.getLong());
    }
}
