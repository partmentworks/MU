#include "querydatadecoder.h"
#include <stdio.h>
#include <string.h>
#include <sstream>
#include <iomanip> //for std::setw()
#include "yt/network/clientsocket.h"
#include "yt/network/netapp.h"
#include "yt/network/netproxy.h"
#include "yt/network/alarm.h"
#include "yt/log/log.h"

struct QueryCmdInfo
{
    const char* cmd;
    const char* desc;
};

#define MAXCMD 3
QueryCmdInfo strcmd[MAXCMD] =
{
    { "help",           "" },
    { "writerunlog",    "输入:writerunlog --- 打印RUNLOG日志" },
    { "notwriterunlog", "输入:notwriterunlog --- 停止打印RUNLOG日志" },
};

int QueryDataDecoder::OnPackage(ClientSocketBase *pClient, const char* buf, size_t buflen)
{
    char inbuf[64];
    if (buflen > sizeof(inbuf)-1)
    {
        pClient->Close();
        return -1;
    }
    memcpy(inbuf, buf, buflen);
    inbuf[buflen-1] = 0;
    vector<string> allIn;
    stringsplit(inbuf, " ", allIn);
    string outbuf;
    for (size_t i = 0; i < MAXCMD; i++)
    {
        if (strncmp(strcmd[i].cmd, inbuf, strlen(strcmd[i].cmd)) != 0)
            continue;
        switch (i)
        {
            case 0:
	            {
	                ostringstream os;
	                for (size_t i = 0; i < MAXCMD; i++)
	                {
	                    os << (i + 1) << "."<< std::left << std::setw(16) << std::setfill(' ') << strcmd[i].cmd<< ":"<< strcmd[i].desc << "\n";
	                    outbuf = os.str();
	                }
	            }
                break;
            case 1:
	            {
	                WriteRunLog();
	                outbuf = "write run log ok!\n";
	            }
                break;
            case 2:
	            {
	                NotWriteRunLog();
	                outbuf = "not write run log ok!\n";
	            }
                break;
            default:               
                break;
        }// end switch
    }// end for-loop
    if (outbuf.empty())
        outbuf = "invalid cmd!\n";
    pClient->SendBuf(outbuf.c_str(), outbuf.length());
    return 0;
}
void QueryDataDecoder::stringsplit(const char *str, const char seps[], vector<string>& stringvector)
{
    string strtemp(str);
    char *token;
    char *mybuf = NULL;
    token = strtok_r(&strtemp[0], seps, &mybuf);
    while (token != NULL)
    {
        stringvector.push_back(token);
        token = strtok_r(NULL, seps, &mybuf);
    }
}
