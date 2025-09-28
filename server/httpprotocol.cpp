#include "httpprotocol.h"

bool CHttpProtocol::EncodeRequest(string& outbuf, const string& host, const string& method, const string& url, map<string, string>* pargs,const string& body, map<string, string>* phttphead)
{
	outbuf = method;
	outbuf += " ";
	outbuf += url;
	if (pargs != NULL && pargs->size() > 0)
	{
		outbuf += "?";
		for (map<string, string>::iterator it = pargs->begin();it != pargs->end();it++)
		{
			if (it != pargs->begin())
					outbuf += "&";
			outbuf += it->first;outbuf += "=";
			string endata;UrlEncode(it->second, endata);
			outbuf += endata;
		}
	}
	outbuf += " HTTP/1.1\r\n";
	outbuf += "Connection: keep-alive\r\n";
	outbuf += "Host: ";outbuf += host;outbuf += "\r\n";
	bool isfindtype = false;
	if (phttphead != NULL)
	{
			for (map<string, string>::iterator it = phttphead->begin();it != phttphead->end();it++)
			{
					outbuf += it->first;outbuf += ": ";outbuf += it->second;outbuf += "\r\n";
					if (it->first == "Content-Type")
							isfindtype = true;
			}
	}
	if (isfindtype == false)
	{
		if (method == "GET")
			outbuf += "Content-Type: application/x-www-form-urlencoded; charset=UTF-8\r\n";
		else
			outbuf += "Content-Type: application/json; charset=UTF-8\r\n";
	}
	if (method != "GET")
	{
		outbuf += "Content-Length: ";
		char clen[16] = { 0 };
		sprintf(clen, "%zu", body.length());
		outbuf += clen;outbuf += "\r\n";
	}
	outbuf += "\r\n";
	if (method != "GET")
		outbuf += body;
	return true;
}
bool CHttpProtocol::EncodeResponse(string& outbuf,const int retstatus,const string& jsondata,const int compresstype,const string& contenttype)
{
	char status[64];
	sprintf(status, "HTTP/1.1 %d \r\n", retstatus);
	outbuf = status;
	outbuf += "Access-Control-Allow-Headers: Content-Type\r\n";
	outbuf += "Access-Control-Allow-Methods: POST, GET, OPTIONS\r\n";
	outbuf += "Access-Control-Allow-Origin: *\r\n";
	outbuf += contenttype;
	outbuf += "\r\n";
	outbuf += "Connection: Close\r\n";
	outbuf += "Pragma: no-cache\r\n";
	if(jsondata.size() == 0)
	{
    	outbuf += "Content-Length: 0\r\n\r\n";
		return true;
	}
	char clen[64] = {0};
	if(compresstype > 1)
	{
		uLong srcLen = jsondata.length();
		uLong bufLen = srcLen + 1024;
		string pressbuff;pressbuff.resize(bufLen);
		int ziplibret = -1;
		if (compresstype == 2)//gzip
			ziplibret = gzcompress((Bytef*)pressbuff.data(), &bufLen, (Bytef*)jsondata.data(), srcLen);
		else if (compresstype == 3)//zlib
			ziplibret = compress((unsigned char *)pressbuff.data(), &bufLen, (unsigned char*)jsondata.data(), srcLen);
		if (Z_OK == ziplibret)
		{//压缩失败了，则按照不压缩返回数据
			sprintf(clen, "Content-Length: %lu\r\n", bufLen);
			outbuf += clen;
			if(compresstype == 2)
				outbuf += "Content-Encoding: gzip\r\n";
			else if(compresstype == 3)
				outbuf += "Content-Encoding: deflate\r\n";
			outbuf += "\r\n";
			outbuf.append(pressbuff.data(), bufLen);
			return true;
		}
	}
	sprintf(clen, "Content-Length: %lu\r\n", jsondata.length());
	outbuf += clen;
	outbuf += "\r\n";
	outbuf += jsondata;
	return true;
}
bool CHttpProtocol::DecodeRequest(string& method,string& path,map<string,string>& head,map<string,string>& args,string& body,const string& request)
{
	string::size_type headendpos = request.find("\r\n\r\n");
	if(headendpos == string::npos)
		return false;
	string headdata = request.substr(0,headendpos+2);
	string url;
	ParseRequestHttpHead(method,url,head,headdata);
	string querystring;
	string::size_type pos = url.find_first_of('?', 0);
	if (pos == string::npos)//没有传入参数
		path = url;
	else
	{
		path.assign(url.c_str(), pos);
		if(url.length() > pos + 1){
			querystring.assign(url.c_str() + pos + 1, url.length() - pos - 1);
			SplitHttpBody(args,UrlDecode(querystring));
		}
	}
	if(request.size() > headendpos + 4)
		body += request.substr(headendpos + 4);
	return true;
}
bool CHttpProtocol::DecodeResponse(int& status,map<string,string>& head,string& body,const string& retdata)
{
	string::size_type headendpos = retdata.find("\r\n\r\n");
	if(headendpos == string::npos)
		return false;
	string headdata = retdata.substr(0,headendpos+2);
	ParseResponseHttpHead(status,head,headdata);
	if(GetHeadValue(head,"Content-Length") != "")
		body = retdata.substr(headendpos+4);
	else if(strlower(GetHeadValue(head,"Transfer-Encoding")).find("chunked") != string::npos)
	{
		char* pos_start = (char*)&(retdata[headendpos + 4]);
		char* pos_end = strstr((char*)pos_start,"\r\n");
		while(pos_end != NULL)
		{
			size_t piece_headlen = (pos_end - pos_start + 2);               
			size_t piece_datalen = strtol(pos_start,NULL, 16);
			size_t piecelen = piece_headlen + piece_datalen + 2;
			if(piece_datalen == 0)
				break;
			body.append(pos_end+2,piece_datalen);
			pos_start += piecelen;
			pos_end = strstr((char*)pos_start,"\r\n");
		}            
	}
	else
		return false;      
	if(strlower(GetHeadValue(head,"Content-Encoding")).find("gzip") != string::npos)
	{//需要解压
		int destlen = (body.size()/1024+1)*1024*20;
		string newresponse;newresponse.resize(destlen);
		int ret = Decompress(body.data(),body.size(),(char*)newresponse.data(),destlen);
		if(ret < 0)
			return false;
		newresponse.erase(ret,newresponse.size()-ret);
		body = newresponse;
	}
	return true;
}
int CHttpProtocol::Decompress(const char * src, int srcLen, char * dst, int dstLen)
{
	z_stream strm;
	strm.zalloc = NULL;
	strm.zfree = NULL;
	strm.opaque = NULL;

	strm.avail_in = srcLen;
	strm.avail_out = dstLen;
	strm.next_in = (Bytef *)src;
	strm.next_out = (Bytef *)dst;

	int err = inflateInit2(&strm, MAX_WBITS+16);
	if (err != Z_OK)
	{
		inflateEnd(&strm);
		return -1;
	}
	err = inflate(&strm, Z_FINISH);
	inflateEnd(&strm);
	if (err != Z_STREAM_END)
		return -1;
	return strm.total_out;
}
int CHttpProtocol::gzcompress(Bytef *zdata, uLong *nzdata, Bytef *data, uLong ndata)
{
	z_stream c_stream;
	int err = 0;
	if (data && ndata > 0) {
		c_stream.zalloc = NULL;
		c_stream.zfree = NULL;
		c_stream.opaque = NULL;
		if (deflateInit2(&c_stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, MAX_WBITS + 16, 8, Z_DEFAULT_STRATEGY) != Z_OK)
			return -1;
		c_stream.next_in = data;
		c_stream.avail_in = ndata;
		c_stream.next_out = zdata;
		c_stream.avail_out = *nzdata;
		while (c_stream.avail_in != 0 && c_stream.total_out < *nzdata) {
			if (deflate(&c_stream, Z_NO_FLUSH) != Z_OK)
				return -1;
		}
		if (c_stream.avail_in != 0) return c_stream.avail_in;
		for (;;) {
			if ((err = deflate(&c_stream, Z_FINISH)) == Z_STREAM_END)
				break;
			if (err != Z_OK)
				return -1;
		}
		if (deflateEnd(&c_stream) != Z_OK)
			return -1;
		*nzdata = c_stream.total_out;
		return Z_OK;//成功
	}
	return -1;
}
string CHttpProtocol::GetHeadValue(map<string,string>& head,const string& name)
{
	string namefind = strlower(name);
	string value;
	for(map<string,string>::iterator it = head.begin();it != head.end();it++)
	{
		string namenow = strlower(it->first);
		if(namenow == namefind)
		{
			value = it->second;
			break;
		}
	}
	return value;
}
string CHttpProtocol::GetZipType(map<string,string>& head)
{
	string ziptype = strlower(GetHeadValue(head,"Accept-Encoding"));
	if(ziptype.find("gzip") != string::npos)
		return "gzip";
	else if(ziptype.find("deflate") != string::npos)
		return "deflate";
	return "";
}
bool CHttpProtocol::SplitHttpHead(vector<string>& headlines,const string& head)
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
void CHttpProtocol::SplitHttpArg(string& key, string& value,const string& arg)
{
	string::size_type pos = arg.find_first_of('=', 0);
	if (pos != string::npos)
	{
		key.assign(arg.c_str(), pos);
		value.assign(arg.c_str() + pos + 1, arg.length() - pos - 1);
		return;
	}
	key = "";
	value = arg;
}
void CHttpProtocol::SplitHttpBody(map<string, string>& allargs,const string& body)
{
	string::size_type lastpos = 0;
	string::size_type pos = body.find("&",lastpos);
	while(pos != string::npos)
	{
		string arg = body.substr(lastpos,pos-lastpos);
		string key,value;
		SplitHttpArg(key,value,arg);
		allargs[key] = value;
		lastpos = pos+1;
		pos = body.find("&",lastpos);
	}
	if(lastpos != body.size())
	{
		string key,value;
		SplitHttpArg(key,value,body.substr(lastpos));
		allargs[key] = value;
	}
}
string CHttpProtocol::strlower(const string &str)
{
	string retstr = str;
	for (size_t i = 0; i < str.size(); i++)
		retstr[i] = tolower(str[i]);
	return retstr;
}    
string CHttpProtocol::trim(const string &str)
{
	return rtrim(ltrim(str));
}
string CHttpProtocol::ltrim(const string &str)
{
	string::size_type pos = str.find_first_not_of(' ');
	if (pos == string::npos)
		return str;
	return str.substr(pos, str.size() - pos);
}
string CHttpProtocol::rtrim(const string &str)
{
	string::size_type pos = str.find_last_not_of(' ');
	if (pos == string::npos)
		return str;
	return str.substr(0, pos + 1);
}
char CHttpProtocol::dec2hexChar(short int n)
{
	if (0 <= n && n <= 9)
		return char(short('0') + n);
	else if (10 <= n && n <= 15)
		return char(short('A') + n - 10);
	else
		return char(0);
}
string CHttpProtocol::UrlEncode(const string &URL, string& result)
{
	for (unsigned int i = 0; i < URL.size(); i++) 
	{
		char c = URL[i];
		if (('0' <= c && c <= '9') || ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '/' || c == '.' || c == '-') 
			result += c;
		else 
		{
			int j = (short int)c;
			if (j < 0)
					j += 256;
			int i1, i0;
			i1 = j / 16;
			i0 = j - i1 * 16;
			result += '%';
			result += dec2hexChar(i1);
			result += dec2hexChar(i0);
		}
	}
	return result;
}
char CHttpProtocol::fromHex(const char &x)
{
	return isdigit(x) ? x - '0' : x - 'A' + 10;
}
string CHttpProtocol::UrlDecode(const string& src)
{
	string dst;
	if (src.size() == 0)
		return dst;
	for (size_t ix = 0; ix < src.size(); ix++)
	{
		char ch = 0;
		if (src[ix] == '%')
		{
			if (src.size() >= ix + 2)
			{
				ch = (fromHex(src[ix + 1]) << 4);
				ch |= fromHex(src[ix + 2]);
				ix += 2;
			}
		}
		else if (src[ix] == '+')
		{
			ch = ' ';
		}
		else
		{
			ch = src[ix];
		}
		dst += (char)ch;
	}
	return dst;
}
bool CHttpProtocol::ParseResponseHttpHead(int& httpstatus,map<string,string>& httphead,const string& headdata)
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
bool CHttpProtocol::ParseRequestHttpHead(string& method,string& url,map<string,string>& httphead,const string& headdata)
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
			method.assign(line.data(),spacepos);
			spacepos = line.find(" ",spacepos+1);
			if(spacepos == string::npos)
				return false;
			url.assign(line.data()+method.size()+1,spacepos-method.size()-1);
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