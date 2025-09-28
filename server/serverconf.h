#pragma once
#include <map>
#include <string>
#include <set>
#include <vector>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <json.h>
#include "yt/util/jsonobjguard.h"
#include "yt/xml/tinyxml.h"
#include "yt/log/log.h"
using namespace std;
using namespace yt;
class TiXmlElement;

struct BasicInfo
{
    string m_logdir;
	string m_logprefix;
    int m_listenport;
    string m_queryhost;
    int m_queryport;
    int m_reqtimeout;
    string m_abidir;
};

struct ClientConn
{
public:	
    string m_ip;
    int m_port;
    int m_maxoneinpacklen;
    int m_maxinpacklen; 
    int m_maxoutpacklen;
    int m_conntimeout;
    int m_packtimeout;
    int m_heartbeat;
    int m_maxclientcount;
    int m_threadcount;
    ClientConn():m_ip("0.0.0.0"),m_port(0),m_maxoneinpacklen(10485760),m_maxinpacklen(10485760),m_maxoutpacklen(104857600),m_conntimeout(10),m_packtimeout(15),m_heartbeat(60),m_maxclientcount(999999),m_threadcount(8){}
};

struct MysqlInfo
{
	string m_ip;
	int m_port;
	string m_user;
	string m_pwd;
	string m_db;
	int m_conntimeout;
};

class ServerConf
{
public:
	static ServerConf* Instance()
	{
		static ServerConf sconf;
		return &sconf;
	}
	bool Read(const char* filename);	
	bool GetMapFromJson(map<string,string>& strRet,const string& jsondata);
	bool GetMapFromJson(map<string,string>& strRet,json_object* jReqObj);
	bool GetVectorFromJson(vector<string>& strRet,const string& jsondata);
	bool GetVectorFromJson(vector<string>& strRet,json_object* jReqObj);		
	bool GetVectorMapFromJson(vector< map<string,string> >& strRet,const string& jsondata);
	bool GetVectorMapFromJson(vector< map<string,string> >& strRet,json_object* jReqObj);
	string GetJsonFromMap(map<string,string>& strInput,bool isCheckJson = false);
	string GetJsonFromVector(vector<string>& strInput,bool isCheckJson = false);
	string GetJsonFromVectorMap(vector< map<string,string> >& strInput);
private:
	ServerConf(): m_servtype("chaingame"){}
	~ServerConf(){};
    bool ReadXml();
	bool ReadBasicCfg(const TiXmlElement* pelement);
	bool ReadClientCfg(const TiXmlElement* pelement);
    bool ReadMysqlCfg(const TiXmlElement* pelement);
    bool ReadXmlString(string& value,const TiXmlElement* pelement,const string& key,const string& pdefault);
    bool ReadXmlInt(int& value,const TiXmlElement* pelement,const string& key,const int pdefault);
public:
    BasicInfo m_basic;
    ClientConn m_client;
    MysqlInfo m_MysqlInfo;

	string m_servtype;
    string m_cfgfilename;
	string m_datadir;
};

