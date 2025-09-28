#pragma once
#include <string>
using namespace std;
enum 
{
	RESPONSE_SUCCESS = 0,
	RESPONSE_OK_NOOUTBUFF,
	//内部处理出错
	RESPONSE_ERR_TIMEOUT,
	RESPONSE_ERR_NOTSUPPORTCMD,   
	RESPONSE_ERR_REQ_INFO,   
	//外部错误
	RESPONSE_ERR_DEAL,
	RESPONSE_ERR_COUNT
};
struct CRequestHeader
{
	int clientid;
	string method;
	string path;
	map<string,string> head;//请求的头部信息
	map<string,string> args;//请求收到的参数
	string body;//请求的body内容
	string ziptype;//压缩类型 gzip deflate
	string m_outdata;//返回的json
	int m_resonsecode;//返回的http code
	map<string,string> m_responsehead;//返回的头部信息
	string ToString()
	{
		string str = "method:" + method + " path:" + path + " head:{";
		for(map<string,string>::iterator it = head.begin();it != head.end();it++)
			str += it->first + ":" + it->second + ",";
		str += "} args:{";
		for(map<string,string>::iterator it = args.begin();it != args.end();it++)
			str += it->first + ":" + it->second + ",";
		str += "}";
		return str;
	}
};