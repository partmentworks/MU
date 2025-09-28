
#include "serverconf.h"

bool ServerConf::Read(const char* filename)
{
	m_datadir = "./data/";
	if(access(m_datadir.data(), F_OK) < 0)
	{
		if (mkdir(m_datadir.data(), 0777) != 0)
		{
			AC_ERROR("Create directory failure. path=%s", m_datadir.c_str());
			return false;
		}
	}
	m_datadir += m_servtype;
	if(access(m_datadir.data(), F_OK) < 0)
	{
		if (mkdir(m_datadir.data(), 0777) != 0)
		{
			AC_ERROR("Create directory failure. path=%s", m_datadir.c_str());
			return false;
		}
	}
	srand(time(NULL));
	m_cfgfilename = filename;
	return ReadXml();
}
bool ServerConf::ReadXml()
{
	TiXmlDocument doc(m_cfgfilename);
	if (!doc.LoadFile())
	{
		AC_ERROR("load file %s error!", m_cfgfilename.c_str());
		return false;
	}
	TiXmlElement* root = doc.FirstChildElement("config");
	if(!root)
	{
		AC_ERROR("config not exists!");
		return false;
	}
	if (false == ReadBasicCfg(root->FirstChildElement("basic"))
		|| false == ReadClientCfg(root->FirstChildElement("client"))
		|| false == ReadMysqlCfg(root->FirstChildElement("mysql")))
	{
		return false;
	}
	return true;
}
bool ServerConf::ReadBasicCfg(const TiXmlElement* pelement)
{
	if(pelement == NULL)
	{
		AC_ERROR("config:basic not exists!");
		return false;
	}
	if(false == ReadXmlInt(m_basic.m_listenport,pelement,"listenport",0))
	{
		AC_ERROR("config:basic:listenport not exists!");
		return false;
	}
	ReadXmlString(m_basic.m_logdir,pelement,"logdir","./log/");
	ReadXmlString(m_basic.m_logprefix,pelement,"logprefix",m_servtype);
	ReadXmlString(m_basic.m_queryhost,pelement,"queryhost",m_servtype);
	ReadXmlInt(m_basic.m_queryport,pelement,"queryport",m_basic.m_listenport-1);
	ReadXmlInt(m_basic.m_reqtimeout,pelement,"reqtimeout",15);
	ReadXmlString(m_basic.m_abidir,pelement,"abi","./abi/");
	int runlog = -1;
	ReadXmlInt(runlog,pelement,"runlog",0);
	if (runlog == 1)
		WriteRunLog();
	return true;
}
bool ServerConf::ReadClientCfg(const TiXmlElement* pelement)
{
	if(pelement == NULL)
	{
		m_client.m_port = m_basic.m_listenport;
		return true;
	}
	ReadXmlString(m_client.m_ip,pelement,"host","0.0.0.0");
	ReadXmlInt(m_client.m_port,pelement,"port",m_basic.m_listenport);
	ReadXmlInt(m_client.m_maxoneinpacklen,pelement,"maxoneinpacklen",10485760);
	ReadXmlInt(m_client.m_maxinpacklen,pelement,"maxinpacklen",10485760);
	ReadXmlInt(m_client.m_maxoutpacklen,pelement,"maxoutpacklen",104857600);
	ReadXmlInt(m_client.m_conntimeout,pelement,"conntimeout",10);
	ReadXmlInt(m_client.m_packtimeout,pelement,"packtimeout",15);
	ReadXmlInt(m_client.m_heartbeat,pelement,"heartbeat",60);
	ReadXmlInt(m_client.m_maxclientcount,pelement,"maxclient",999999);
	ReadXmlInt(m_client.m_threadcount,pelement,"workthread",8);
	return true;
}
bool ServerConf::ReadMysqlCfg(const TiXmlElement* pelement)
{
	if(pelement != NULL)
	{
		ReadXmlString(m_MysqlInfo.m_ip,pelement,"ip","127.0.0.1");
		ReadXmlInt(m_MysqlInfo.m_port,pelement,"port",3306);
		ReadXmlString(m_MysqlInfo.m_user,pelement,"user","cgameproc");
		ReadXmlString(m_MysqlInfo.m_pwd,pelement,"passwd","cgameproPWD2025#");
		ReadXmlString(m_MysqlInfo.m_db,pelement,"db","cgame");
		ReadXmlInt(m_MysqlInfo.m_conntimeout,pelement,"conntimeout",10);
	}
	return true;
}
bool ServerConf::GetMapFromJson(map<string,string>& strRet,const string& jsondata)
{
	json_object *jReqObjAll = json_tokener_parse(jsondata.c_str());
	if ((NULL == jReqObjAll) || (is_error(jReqObjAll)) || (json_type_object != json_object_get_type(jReqObjAll)))
	{
		AC_ERROR("Parse json err:%s",jsondata.c_str());
		return false;
	}
	JsonObjGuard g(jReqObjAll);
	return GetMapFromJson(strRet,jReqObjAll);
}
bool ServerConf::GetMapFromJson(map<string,string>& strRet,json_object* jReqObj)
{
	for (struct lh_entry *entry = json_object_get_object(jReqObj)->head; entry; entry = entry->next)
	{ //解析交易数据
		string jsonkey = (char *)entry->k;
		json_object *jsonval = (struct json_object *)entry->v;
		if (jsonval == NULL || is_error(jsonval))
			return false;
		string jsondata = json_object_get_string(jsonval);
		strRet[jsonkey] = jsondata;
	}
	return true;
}
bool ServerConf::GetVectorFromJson(vector<string>& strRet,const string& jsondata)
{
	json_object *jReqObjAll = json_tokener_parse(jsondata.c_str());
	if ((NULL == jReqObjAll) || (is_error(jReqObjAll)) || (json_type_array != json_object_get_type(jReqObjAll)))
	{
		AC_ERROR("Parse json err:%s",jsondata.c_str());
		return false;
	}
	JsonObjGuard g(jReqObjAll);
	return GetVectorFromJson(strRet,jReqObjAll);
}
bool ServerConf::GetVectorFromJson(vector<string>& strRet,json_object* jReqObj)
{
	for(int i=0;i<json_object_array_length(jReqObj);i++)
	{
		json_object *jsubObj = json_object_array_get_idx(jReqObj,i);
		if((NULL == jsubObj) || (is_error(jsubObj)))
			return false;
		string jsondata = json_object_get_string(jsubObj);
		strRet.push_back(jsondata);
	}
	return true;
}
bool ServerConf::GetVectorMapFromJson(vector< map<string,string> >& strRet,const string& jsondata)
{
	json_object *jReqObjAll = json_tokener_parse(jsondata.c_str());
	if ((NULL == jReqObjAll) || (is_error(jReqObjAll)) || (json_type_array != json_object_get_type(jReqObjAll)))
	{
		AC_ERROR("Parse json err:%s",jsondata.c_str());
		return false;
	}
	JsonObjGuard g(jReqObjAll);
	return GetVectorMapFromJson(strRet,jReqObjAll);
}
bool ServerConf::GetVectorMapFromJson(vector< map<string,string> >& strRet,json_object* jReqObj)
{
	for(int i=0;i<json_object_array_length(jReqObj);i++)
	{
		json_object *jsubObj = json_object_array_get_idx(jReqObj,i);
		if((NULL == jsubObj) || (is_error(jsubObj)))
			return false;
		string jsondata = json_object_get_string(jsubObj);
		map<string,string> substrRet;
		if(false == GetMapFromJson(substrRet,jsondata))
			return false;
		strRet.push_back(substrRet);
	}
	return true;
}
string ServerConf::GetJsonFromMap(map<string,string>& strInput,bool isCheckJson)
{
	json_object *obj = json_object_new_object();
	JsonObjGuard gobj(obj);
	for(map<string,string>::iterator it = strInput.begin();it != strInput.end();it++)
	{
		const string& jsondata = it->second;
		if(isCheckJson == true && (jsondata.size() > 1 && ((jsondata[0]=='{' && jsondata[jsondata.size()-1]=='}') || (jsondata[0]=='[' && jsondata[jsondata.size()-1]==']'))))
			json_object_object_add(obj,it->first.data(),json_tokener_parse(jsondata.data()));
		else
			json_object_object_add(obj,it->first.data(),json_object_new_string(jsondata.data()));
	}
	string strRet = json_object_to_json_string(obj);
	return strRet;
}
string ServerConf::GetJsonFromVector(vector<string>& strInput,bool isCheckJson)
{
	json_object *arr = json_object_new_array();
	JsonObjGuard garr(arr);
	for(size_t i=0;i<strInput.size();i++)
	{	
		const string& jsondata = strInput[i];
		if(isCheckJson == true && (jsondata.size() > 1 && ((jsondata[0]=='{' && jsondata[jsondata.size()-1]=='}') || (jsondata[0]=='[' && jsondata[jsondata.size()-1]==']'))))
			json_object_array_add(arr,json_tokener_parse(jsondata.data()));
		else
			json_object_array_add(arr,json_object_new_string(jsondata.data()));
	}
	string strRet = json_object_to_json_string(arr);
	return strRet;
}
string ServerConf::GetJsonFromVectorMap(vector< map<string,string> >& strInput)
{
	json_object *arr = json_object_new_array();
	JsonObjGuard garr(arr);
	for(size_t i=0;i<strInput.size();i++)
	{
		map<string,string>& subinfo = strInput[i];
		json_object *obj = json_object_new_object();
		for(map<string,string>::iterator it = subinfo.begin();it != subinfo.end();it++)
			json_object_object_add(obj,it->first.data(),json_object_new_string(it->second.data()));
		json_object_array_add(arr,obj);
	}
	string strRet = json_object_to_json_string(arr);
	return strRet;
}
bool ServerConf::ReadXmlString(string& value,const TiXmlElement* pelement,const string& key,const string& pdefault)
{
	const char* str = pelement->Attribute(key.data());
	if (!str)
	{
		value = pdefault;
		return false;
	}
	value = str;
	return true;
}
bool ServerConf::ReadXmlInt(int& value,const TiXmlElement* pelement,const string& key,const int pdefault)
{
	const char* str = pelement->Attribute(key.data(),&value);
	if (!str)
	{
		value = pdefault;
		return false;
	}
	return true;
}