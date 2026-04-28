#include <libpq-fe.h>
#include <map>
#include <string>
#include "sohparameter.h"

void write_to_db(PGconn *conn, std::map< std::string,
                 std::pair<long, bool> > &idMap,
                 std::string sta,
                 SOHParameter &sohParam,
                 double tm);


std::map<std::string, std::pair<long, bool>> LoadIdMap(PGconn *conn);
PGconn * open_soh_db(std::string dbserver,
                     std::string db,
                     std::string dbuser,
                     std::string dbpassword);
void close_soh_db(PGconn *conn);
