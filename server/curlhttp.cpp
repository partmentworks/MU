#include "curlhttp.h"
namespace xww
{
	static size_t OnCurlHeaderData(char *buffer, size_t size, size_t nitems, void *userdata) 
	{
		size_t total_size = size * nitems;
		string* str = dynamic_cast<string*>((string *)userdata);
		if( NULL == str || NULL == buffer )
			return 0;
		char* pData = (char*)buffer;
		str->append(pData, size * nitems);
		return total_size;
	}
	static size_t OnCurlWriteData(void* buffer, size_t size, size_t nmemb, void* lpVoid)
	{
		string* str = dynamic_cast<string*>((string *)lpVoid);
		if( NULL == str || NULL == buffer )
			return 0;
		char* pData = (char*)buffer;
		str->append(pData, size * nmemb);
		return size * nmemb;
	}
	/*static size_t OnCurlReadData(void *ptr, size_t size, size_t nmemb, void *stream)  
	{//回调函数，将MIME协议的拼接的字符串由libcurl发出   
		size_t num_bytes = size * nmemb;  
		char* data = (char*)ptr;  
		stringstream* strstream = (stringstream*)stream;  
		strstream->read(data, num_bytes);  
		return strstream->gcount();  
	}*/
	bool CCurlHttp::Init()
	{
		curl_global_init(CURL_GLOBAL_ALL);
		return true;
	}
	bool CCurlHttp::UnInit()
	{
		curl_global_cleanup();
		return true;
	}
	bool CCurlHttp::Send(int& responsecode,map<string,string>& responsehead,string& response,const string& url,const string& methord,map<string,string>* requestheader,const string& postbody,int timeout)
	{
		CURL* m_curl = curl_easy_init();
		if(NULL == m_curl)
			return false;
		curl_easy_setopt(m_curl, CURLOPT_HEADERFUNCTION, OnCurlHeaderData);
		curl_easy_setopt(m_curl, CURLOPT_READFUNCTION, NULL);//暂时不需要设置
		curl_easy_setopt(m_curl, CURLOPT_WRITEFUNCTION, OnCurlWriteData);
		curl_easy_setopt(m_curl, CURLOPT_NOSIGNAL, 1);
		curl_easy_setopt(m_curl, CURLOPT_SSL_VERIFYPEER, false);
		curl_easy_setopt(m_curl, CURLOPT_SSL_VERIFYHOST, false);
		curl_easy_setopt(m_curl, CURLOPT_URL, url.data());
        map<string,string> HttpHeader;
        if(requestheader != NULL && requestheader->size() > 0)
            HttpHeader = *requestheader;
        if(methord != "GET")
        {
            if(methord == "POST")
                curl_easy_setopt(m_curl, CURLOPT_POST, 1);
            else
                curl_easy_setopt(m_curl, CURLOPT_CUSTOMREQUEST,methord.data());
            curl_easy_setopt(m_curl, CURLOPT_POSTFIELDS, postbody.data());
            HttpHeader["Content-Type"] = "application/json";
        }else
            HttpHeader["Content-Type"] = "application/x-www-form-urlencoded";
		HttpHeader["Connection"] = "keep-alive";
		string responseheadstr;
		curl_easy_setopt(m_curl, CURLOPT_HEADERDATA, (void*)&responseheadstr);
		curl_easy_setopt(m_curl, CURLOPT_WRITEDATA, (void*)&response);
		curl_easy_setopt(m_curl, CURLOPT_CONNECTTIMEOUT, timeout);
		curl_easy_setopt(m_curl, CURLOPT_TIMEOUT, timeout);
        struct curl_slist* headers = NULL;
        for(map<string,string>::iterator it = HttpHeader.begin();it != HttpHeader.end();it++)
        {
            string headtag = it->first + ": "+ it->second;
            headers = curl_slist_append(headers,headtag.data());
        }
		curl_easy_setopt(m_curl, CURLOPT_HTTPHEADER, headers);
		bool bret = true;
		if(CURLE_OK != curl_easy_perform(m_curl))
			bret = false;
		else
			ParseResponseHttpHead(responsecode,responsehead,responseheadstr);
		if(headers != NULL)
			curl_slist_free_all(headers);
		curl_easy_cleanup(m_curl);
		return bret;
	}
	string CCurlHttp::trim(const string &str)
	{
		return rtrim(ltrim(str));
	}
	string CCurlHttp::ltrim(const string &str)
	{
		string::size_type pos = str.find_first_not_of(' ');
		if (pos == string::npos)
			return str;
		return str.substr(pos, str.size() - pos);
	}
	string CCurlHttp::rtrim(const string &str)
	{
		string::size_type pos = str.find_last_not_of(' ');
		if (pos == string::npos)
			return str;
		return str.substr(0, pos + 1);
	}
	bool CCurlHttp::ParseResponseHttpHead(int& httpstatus,map<string,string>& httphead,const string& headdata)
	{
		vector<string> headvec;
		if(SplitHttpHead(headvec,headdata) == false || headvec.size()<1)
			return false;
		for(size_t i=0;i<headvec.size();i++)
		{
			string& line = headvec[i];
			if(i == 0)
			{
				string::size_type spacepos = line.find(" ");
				if(spacepos == string::npos)
					return false;
				httpstatus = atol(line.c_str()+spacepos);
			}
			else
			{
				string::size_type fieldpos = line.find_first_of(':', 0);
				if (fieldpos == string::npos)
					continue;
				string fieldkey(line.c_str(), fieldpos);
				string fieldval(line.c_str()+ fieldpos + 1);
				httphead[fieldkey] = trim(fieldval);
			}
		}
		return true;
	}
	bool CCurlHttp::SplitHttpHead(vector<string>& headlines,const string& head)
	{
		string::size_type lastpos = 0;
		string::size_type pos = head.find("\r\n",lastpos);
		while(pos != string::npos)
		{
			string line = head.substr(lastpos,pos-lastpos);
			lastpos = pos+2;
			headlines.push_back(line);
			pos = head.find("\r\n",lastpos);
		}
		return true;
	}
}