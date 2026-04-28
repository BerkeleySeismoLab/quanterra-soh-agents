#include <libpq-fe.h>
#include <string>
#include <set>
#include <map>
#include <ctime>
#include <stdio.h>
#include <cstdio>
#include <string.h>
#include <thread>
#include <cstdlib>
#include <stdexcept>
#include <unistd.h>
#include <string>

#include "util.h"
#include "sohparameter.h"

PGconn * open_soh_db(std::string dbserver,
                     std::string db,
                     std::string dbuser,
                     std::string dbpassword);
void close_soh_db(PGconn *conn);
std::map<std::string, std::pair<long, bool>> LoadIdMap(PGconn *conn);

static void insert_text_value_into_table(PGconn *conn, long param_id, double tm, const char  *s_value);


static std::string _makeConnectString(const char *db, const char *dbuser,
        const char *dbpassword, const char *dbserver, int dbport)
{
    char cSQL[256];
    snprintf(cSQL, sizeof(cSQL),
            "host=%s port=%d dbname=%s user=%s password=%s", dbserver, dbport,
            db, dbuser, dbpassword);
    return std::string(cSQL);
}


long create_new_param_id(PGconn *conn, std::string param_name, bool isText)
{
    char sql[256];
    long id;
    std::string sId;
    PGresult *res;


    snprintf(sql, sizeof(sql)-1, "insert into soh_params_map(param_name, is_text) values('%s', %s) RETURNING param_id", param_name.c_str(), (isText? "true":"false"));

    res = PQexec(conn, sql);

    if (PQresultStatus(res) != PGRES_TUPLES_OK)
    {
        fprintf(stderr, "Select failed: %s", PQresultErrorMessage(res));

        PQclear(res);
        return -1; // Fatal error
    }

    int rows = PQntuples(res);

    if( rows>0)
    {
        sId = PQgetvalue(res, 0, 0);
        id = std::stod(sId); 
        PQclear(res);
        return id;
    }
    return -1; // Something wrong with the database

}

std::map<std::string, std::pair<long, bool>> LoadIdMap(PGconn *conn)
{
    std::map<std::string, std::pair<long, bool>> paramMap;
    
    char cSQL[256] = { 0 };
    std::string sId;
    PGresult *res;

/*    snprintf(cSQL, 
             sizeof(cSQL)-1,
             "select param_name, param_id, is_text from soh_params_map where param_name like '[Q660]:%'");*/
    strncpy(cSQL, "select param_name, param_id, is_text from soh_params_map where param_name like '[Q660]:%'", sizeof(cSQL)-1);
    res = PQexec(conn, cSQL);
    printf(cSQL);
    int rows = PQntuples(res);
    printf("\n %d", rows);

    for(long i=0; i<rows; ++i)
    {
        std::string is_text_s = PQgetvalue(res, i, 2);
        bool is_text;
        if( is_text_s.find("f") == 0)
        {
            is_text = false;
        }
        else
        {
            is_text = true;
        }
        std::pair<long, bool> tmp(std::stoul(PQgetvalue(res, i, 1)), is_text);
        paramMap[PQgetvalue(res, i, 0)] = tmp;
    }
   PQclear(res);
   return paramMap;
}


long get_param_id(PGconn *conn, std::string param, bool is_text)
{
    char cSQL[256] = { 0 };
    long id;
    std::string sId;
    PGresult *res;

    snprintf(cSQL, sizeof(cSQL)-1,
              "select param_id from soh_params_map where param_name='%s';",
              param.c_str());

    res = PQexec(conn, cSQL);

    if (PQresultStatus(res) != PGRES_TUPLES_OK)
    {
        fprintf(stderr, "Select failed: %s", PQresultErrorMessage(res));

        PQclear(res);
        return -1; // Fatal error
    }

    int rows = PQntuples(res);

    if( rows>0)
    {
        sId = PQgetvalue(res, 0, 0);
        id = std::stod(sId);
        PQclear(res);
        return id;
    }

    PQclear(res);
    return create_new_param_id(conn,  param, is_text); 

}



void insert_float_value_into_table(PGconn *conn, long param_id, double tm, double f_value)
{
    char cSQL[256] = {0};
    PGresult *res;

    snprintf(cSQL, 
               sizeof(cSQL)-1,
               "insert into soh_data(param_id,time,value) values (%ld, to_timestamp(%f), %f)",
               param_id,
               tm, 
               f_value);

    res = PQexec(conn, cSQL);


    if (PQresultStatus(res) != PGRES_COMMAND_OK)
    {
        fprintf(stderr, "Insert into table failed: %s",
                PQresultErrorMessage(res));
        PQclear(res);
        return;
    }
    PQclear(res);


  
    return;
}

void update_float_value(PGconn *conn, long param_id, double tm, double f_value)
{
    char cSQL[8192] = {0};
    PGresult *res;

    const char *pSQLFormat = "DO $$   "
                             "DECLARE "
                             "BEGIN   "
                             "if not exists ( select * from soh_data  where param_id=%ld) " 
                             "then "
                             "insert into soh_data(param_id,time,value) values (%ld, to_timestamp(%f), %f); "
                             "else "
                             "update soh_data set value=%f, time=to_timestamp(%f) where param_id=%ld ;"
                             "end if; "
                             "END $$;";





 
              snprintf(cSQL,
               sizeof(cSQL)-1,
               pSQLFormat,
               param_id,
               param_id,
               tm,
               f_value,
               f_value,
               tm,
               param_id);

    printf("\n %s", cSQL);

    res = PQexec(conn, cSQL);


    if (PQresultStatus(res) != PGRES_COMMAND_OK)
    {
        fprintf(stderr, "Insert into table failed: %s",
                PQresultErrorMessage(res));
        PQclear(res);
        return;
    }
    PQclear(res);



    return;
}




void insert_text_value_into_table(PGconn *conn, long param_id, double tm, const char  *s_value)
{
    char cSQL[4096] = {0};
    PGresult *res;

    snprintf(cSQL,
               sizeof(cSQL)-1,
               "insert into soh_text_map(text_string) values ('%s') ON CONFLICT DO NOTHING",
               s_value);

    res = PQexec(conn, cSQL);
    PQclear(res);


    snprintf(cSQL,
               sizeof(cSQL)-1,
               "insert into soh_data(param_id,time,value) values (%ld, to_timestamp(%f), (select text_id from soh_text_map where text_string='%s'))",
               param_id,
               tm,
               s_value);
    printf("\n %s", cSQL);
    res = PQexec(conn, cSQL);


    if (PQresultStatus(res) != PGRES_COMMAND_OK)
    {
        fprintf(stderr, "Insert into table failed: %s",
                PQresultErrorMessage(res));
        PQclear(res);
        return;
    }
    PQclear(res);



    return;
}




void update_text_value(PGconn *conn, long param_id, double tm, const char  *s_value)
{
    char cSQL[8192] = {0};
    PGresult *res;


    const char *pSQLFormat = "DO $$   "
                             "DECLARE "
                             "BEGIN   "
                             "insert into soh_text_map(text_string) values ('%s') ON CONFLICT DO NOTHING;"
                             "if not exists ( select * from soh_data  where param_id=%ld) "
                             "then "
                             "insert into soh_data(param_id,time,value) values (%ld, to_timestamp(%f), (select text_id from soh_text_map where text_string='%s'));"
                             "else "
                             "update soh_data set value=(select text_id from soh_text_map where text_string='%s'), time=to_timestamp(%f) where param_id=%ld ;"
                             "end if; "
                             "END $$;";



    snprintf(cSQL,
               sizeof(cSQL)-1,
               pSQLFormat,
               s_value,
               param_id,
               param_id,
               tm,
               s_value,
               s_value,
               tm, 
               param_id);
    printf("\n %s", cSQL);
    res = PQexec(conn, cSQL);

    
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
    {
        fprintf(stderr, "Insert into table failed: %s",
                PQresultErrorMessage(res));
        PQclear(res);
        return;
    }
    PQclear(res);



    return;
}




void insert_into_table(PGconn *conn, long param_id, double tm, double value)
{
    insert_float_value_into_table(conn,  param_id, tm, value);
    return;
}

void write_to_db(PGconn *conn, std::map<std::string, 
                 std::pair<long, bool>> &idMap, 
                 std::string sta, 
                 SOHParameter &sohParam, 
                 double tm
                )
{
    long param_id = 0;
    std::string sParam;
    bool  is_text;
    sParam = "[Q660]:[" + sta + "]:[" + sohParam.getName() + "]";

    printf("\n %s ", sParam.c_str());

    if (idMap.find(sParam) == idMap.end())
    {
        param_id = get_param_id(conn, sParam, sohParam.getDataType()==SOHParameter::STRING);
        if (param_id < 0) return;
        std::pair<long, bool> pr;
        pr.first = param_id;
        pr.second = (sohParam.getDataType()==SOHParameter::STRING);
    }
    else
    {
        std::pair<long, bool> pr = idMap[sParam];
        param_id      = pr.first;
        is_text = pr.second; 
    }
    if (sohParam.getDataType()==SOHParameter::STRING)
    {   
        if(sohParam.getUpdate())
        {
            update_text_value(conn, param_id, tm, sohParam.getString());
        }
        else
        {
            insert_text_value_into_table(conn, param_id, tm, sohParam.getString());
        }
    }
    else
    {
       double d;
       SOHParameter::DATA_TYPE dtype = sohParam.getDataType();
       switch(dtype)
       {
           case SOHParameter::LONG:
               d = sohParam.getLong();
               break;

           case SOHParameter::DOUBLE:
               d = sohParam.getDouble();
               break;
       }
       if(sohParam.getUpdate())
       {
           update_float_value(conn,  param_id, tm, d);
       }
       else
       {
           insert_float_value_into_table(conn,  param_id, tm, d);
       }
    }

    return;
}




PGconn * open_soh_db(std::string dbserver, 
                     std::string db, 
                     std::string dbuser, 
                     std::string dbpassword)
{
    PGconn *conn;
    int  dbport            = 5432;

    std::string conninfo = _makeConnectString(db.c_str(), dbuser.c_str(), dbpassword.c_str(), dbserver.c_str(), dbport);

    conn = PQconnectdb(conninfo.c_str());

    /* Check to see that the backend connection was successfully made */
    if (PQstatus(conn) != CONNECTION_OK)
    {
        fprintf(stderr, "Connection to database failed: %s",
                PQerrorMessage(conn));
        conn = NULL;
        return conn;
    }
    printf("\n Ok");
    return conn;
}

void close_soh_db(PGconn *conn)
{
  PQfinish(conn);
}
