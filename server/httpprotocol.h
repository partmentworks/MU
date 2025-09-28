#pragma once

#include <map>
#include <vector>
#include <string>
#include <zlib.h>
#include <cstring>

using namespace std;
class CHttpProtocol
{
public:
	static bool EncodeRequest(string& outbuf, const string& host, const string& method, const string& url, map<string, string>* pargs,const string& body, map<string, string>* phttphead);
	static bool EncodeResponse(string& outbuf,const int retstatus,const string& jsondata,const int compresstype,const string& contenttype = "Content-type: application/json;charset=utf-8");
	static bool DecodeRequest(string& method,string& path,map<string,string>& head,map<string,string>& args,string& body,const string& request);
	static bool DecodeResponse(int& status,map<string,string>& head,string& body,const string& response);

	static bool ParseResponseHttpHead(int& httpstatus,map<string,string>& httphead,const string& headdata);
	static bool ParseRequestHttpHead(string& method,string& url,map<string,string>& head,const string& headdata);
	static bool SplitHttpHead(vector<string>& headlines,const string& head);
	static void SplitHttpBody(map<string, string>& allargs,const string& body);
	static void SplitHttpArg(string& key, string& value,const string& arg);
	static string GetZipType(map<string,string>& head);
	static string GetHeadValue(map<string,string>& head,const string& name);
	static string strlower(const string &str);
	static string trim(const string &str);
	static string rtrim(const string &str);
	static string ltrim(const string &str);
	static char fromHex(const char &x);
	static char dec2hexChar(short int n);
	static string UrlDecode(const string& src);
	static string UrlEncode(const string &URL, string& result);
	static int Decompress(const char * src, int srcLen, char * dst, int dstLen);
	static int gzcompress(Bytef *zdata, uLong *nzdata, Bytef *data, uLong ndata);
};
