#pragma once
#include <vector>
#include <map>
#include <sstream>
#include <unistd.h>
#include <json.h>
#include "yt/util/thread.h"
#include "yt/log/log.h"
#include "yt/util/jsonobjguard.h"
#include "mysqlserverstream.h"
#include "commoninfo.h"
#include "serverconf.h"
using namespace yt;
using namespace std;
//对需要发送到链上的交易进行签名
class CSignTransactionThread : public Thread
{
public:
    CSignTransactionThread();
    ~CSignTransactionThread();
    static CSignTransactionThread* Instance()
    {
        static CSignTransactionThread sobj;
        return &sobj;
    }
    virtual bool Init(const int scantimer);
    virtual void Stop();
    virtual void Run();
protected:
    bool Update();
    bool Update2();
    bool Update3();
    bool Save(const int cmd,const string& id,const string& result);
    bool GetUpDown(map<string,string>& kinfo,const string& symbol,const string& exchangetype,const string& url);
    bool m_quit;
    time_t m_scantimer;
    MySqlServerConnect m_dbcnn;
};