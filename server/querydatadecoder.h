#pragma once

#include "yt/network/datadecoder.h"
#include <vector>
#include <string>
using namespace yt;
using namespace std;

class QueryDataDecoder : public DataDecoder_helloworld
{
public:
	virtual int OnPackage(ClientSocketBase *pClient,const char* buf,size_t buflen);
	void stringsplit(const char *str, const char seps[], vector<string>& stringvector);
};

