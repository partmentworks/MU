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
//对用户的私钥进行管理，比如登录后保存用户的key，定时续命等
class CUserKeyThread : public Thread
{
public:
    CUserKeyThread();
    ~CUserKeyThread();
    static CUserKeyThread* Instance()
    {
        static CUserKeyThread sobj;
        return &sobj;
    }
    virtual bool Init(const int scantimer);
    virtual void Stop();
    virtual void Run();
protected:
    bool Update();
    bool Save(const int cmd,const string& id,const string& result);
    bool GetUpDown(map<string,string>& kinfo,const string& symbol,const string& exchangetype,const string& url);
    bool m_quit;
    time_t m_scantimer;
    MySqlServerConnect m_dbcnn;
};