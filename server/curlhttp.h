
#pragma once
#include <sstream>
#include <iostream>  
#include <string>
#include <vector>
#include <map>
#include <curl/curl.h>
using namespace std;
namespace xww
{
	class CCurlHttp
	{
	public:
		static bool Init();
		static bool UnInit();
		static bool Send(int& responsecode,map<string,string>& responsehead,string& response,const string& url,const string& methord = "GET",map<string,string>* requestheader = NULL,const string& postbody = "",int timeout=10);
	private:
		static bool ParseResponseHttpHead(int& httpstatus,map<string,string>& httphead,const string& headdata);
		static bool SplitHttpHead(vector<string>& headlines,const string& head);
		static string trim(const string &str);
		static string rtrim(const string &str);
		static string ltrim(const string &str);
	};
}