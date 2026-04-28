Q330agent and Q660agent are state-of-health agents that run locally to poll 
soh information from Q330 or Q8 datalogges installed in your seismic network.

They are licensed under GPL 2.0:
----------------------------------
Copyright 2022. The Regents of the University of California (Regents). 
Authors: Andrei Akimov, Berkeley Seismological Laboratory. 

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

For the complete terms of the GNU General Public License, please see this URL:
http://www.gnu.org/licenses/gpl-2.0.html
----------------------------------

Q330agent and Q660agent depend on 3rd-party libraries lib330 and lib660, 
also released under GPL 2.0, a copy of which are included here for your 
convenience.

-----------------------------------

I. Build q330 and q660 grafana agents.
 
1. Unpack source the archive with source code:
    tar xzvf g-agents.tar.gz
2. cd g-agents
3. Open file Make.PostgreSQL.include and set correct path to  the shared library and include files for libpq, which is the C application programmer's interface (API) to PostgreSQL
            For example,

    PQ_LIB = /share/apps/pgsql-14/lib
    PQ_INC  = /share/apps/pgsql-14/include
4. make clean
5. make
6. It’s possible that some versions of gcc don’t like old C code. Please send the build messages to bats-multineteork-info@seismo.berkeley.edu and we will try to fix it

7. Copy g-agents/q660agent/q660soh2db and g-agents/q330agent/q330soh2db to some folder and create config files there.

II. Create config files.

To  run q330soh2db and  q660soh2db it’s necessary to create config files

Config file format for q330soh2db:

station-folder  <Station files folder>
db                 <db name>
dbuser          <user name>
dbpassword  <password>
dbserver        <PostgreSQL server ip>

Config file format for  q660soh2db: 

station-folder  <Station files folder>
db                 <db name>
dbuser          <user name>
dbpassword  <password>
dbserver        <PostgreSQL server ip>


Station files folder contains a collection of station ini files in comserv format. 


Q330 Station ini files

Name format: <station>.<network>.<any additional names or nothing>.com1
name should end with .com1
Example: YBH.BK.com1

All station ini files should have comserv text format. However, q330soh2db reads some parameters from the [q330serv] section.

[q330serv]
* q330serv config parameters
udpaddr=<ip address>
baseport=<port number>
dataport=<data port: 0,1>
authcode=<some number, usually 0>
serialnumber=<long hex number>

and station name from the [comserv]

[comserv]
station=YBH

Q660(Q8)  Station ini files

Name format: <station>.<network>.<any additional names or nothing>.com1
name should end with .com1
Example: AZUL.BK.ucbns1.com1

All station ini files should have comserv text format. However, q660soh2db reads some parameters from the [q8serv] section.

[q8serv]
* q8serv config parameters
udpaddr=<ip address>
baseport=<Port number>
password=PASSWORD
serialnumber=<long hex number>

and station name from the [comserv]

[comserv]
station=AZUL

III. Run q330 and q660 grafana agents.

1.  ./q660soh2db <config file>
     Example: ./q660soh2db  q660soh2db.d

2.  ./q330soh2db <config file>
      Example: ./q330soh2db  q330soh2db.d

Both agents scan the station files in the station folder, select either Q8 or Q330 configuration files, load the connection parameters, and acquire state-of-health data from digitizers to populate the database. Since the agents exit after a single poll, they must be scheduled as cron jobs to ensure continuous SOH acquisition.
