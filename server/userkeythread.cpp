#include "timerthread.h"
#include <math.h>
#include "curlclient.h"
CTaskTimerThread::CTaskTimerThread()
    : m_quit(true),m_scantimer(3)
{
}
CTaskTimerThread::~CTaskTimerThread()
{
}
bool CTaskTimerThread::Init(const int scantimer)
{
    m_scantimer = scantimer;
    m_quit = false; 
    MysqlInfo& mysql = ServerConf::Instance()->m_MysqlInfo;
	if (!m_dbcnn.Connect(mysql.m_ip.c_str(), mysql.m_user.c_str(), mysql.m_pwd.c_str(), mysql.m_port, mysql.m_conntimeout,mysql.m_db.c_str(), 60, "utf8"))
	{
		AC_ERROR("Connect patch_mysql error!ip=%s, user=%s, passwd=%s, port=%d, db=%s",mysql.m_ip.c_str(),	mysql.m_user.c_str(),mysql.m_pwd.c_str(),mysql.m_port,mysql.m_db.c_str());
		return false;
	}
    Start();
    return true;
}
void CTaskTimerThread::Stop()
{
    m_quit = true;
}
void CTaskTimerThread::Run()
{
    time_t curr = time(NULL);
    time_t currpool = time(NULL)/30*30+2;
    time_t currbattle = time(NULL)/60*60+rand()%30;
    while(!m_quit)
    {
        if(time(NULL) - curr >= m_scantimer)
        {
            Update();
            curr = time(NULL);
        }
        if(time(NULL) - currpool >= 30)
        {
            Update2();
            currpool = time(NULL)/30*30+2;
        }    
        if(time(NULL) - currbattle >= 60)
        {
            Update3();
            currbattle = time(NULL)/60*60 + 60 + rand()%30;
        }        
        sleep(1);
    }
}
bool CTaskTimerThread::Update3()
{
    vector<string> alldata;
    return ServerConf::Instance()->GetDataFromDb(alldata,"CALL sp_game_update(101,0,'');",&m_dbcnn);
}
bool CTaskTimerThread::Update2()
{
    vector< map<string,string> > alldata;
    if(false == ServerConf::Instance()->GetDataFromDb(alldata,"CALL sp_game_update(0,0,'');",&m_dbcnn))
        return false;
    for(size_t i=0;i<alldata.size();i++)
    {
        map<string,string>& poolinfo = alldata[i];
        if(poolinfo["f_status"] == "1" && atol(poolinfo["f_publish_time"].data()) < time(NULL))
            Save(4,poolinfo["f_id"],"");//发布池子订单
    }
    return true;
}
bool CTaskTimerThread::Update()
{
    vector< map<string,string> > alldata;
    if(false == ServerConf::Instance()->GetDataFromDb(alldata,"CALL sp_game_update(1,0,'');",&m_dbcnn))
        return false;
    for(size_t i=0;i<alldata.size();i++)
    {
        map<string,string>& orderinfo = alldata[i];
        if(orderinfo["f_status"] == "2")
        {//下注结束了
            //size_t userAcount = atoi(orderinfo["f_userA_count"].data());
            //size_t userBcount = atoi(orderinfo["f_userB_count"].data());
            //if(userAcount * userBcount == 0 && userAcount + userBcount > 0)
            map<string,string> kinfoA;
            map<string,string> kinfoB;
            if(false == GetUpDown(kinfoA,orderinfo["f_tokenA"],orderinfo["tokenAQuoteExchangeType"],orderinfo["tokenAQuoteUrl"])
                || false == GetUpDown(kinfoB,orderinfo["f_tokenB"],orderinfo["tokenBQuoteExchangeType"],orderinfo["tokenBQuoteUrl"]))
                continue;
            kinfoA.erase("close");kinfoB.erase("close");
            //[{"symbol":"BTCUSDT","open":"100"},{"symbol":"ETHUSDT","open":"100"}]
            vector< map<string,string> > allkinfo;
            allkinfo.push_back(kinfoA);
            allkinfo.push_back(kinfoB);
            string kinforesult = ServerConf::Instance()->GetJsonFromVectorMap(allkinfo);
            Save(2,orderinfo["f_id"],kinforesult);//处理单边下注的情况
        }
        else if(orderinfo["f_status"] == "3")
        {//交易结束了，需要获取行情数据判断胜负
            map<string,string> kinfoA;
            map<string,string> kinfoB;
            if(false == GetUpDown(kinfoA,orderinfo["f_tokenA"],orderinfo["tokenAQuoteExchangeType"],orderinfo["tokenAQuoteUrl"])
                || false == GetUpDown(kinfoB,orderinfo["f_tokenB"],orderinfo["tokenBQuoteExchangeType"],orderinfo["tokenBQuoteUrl"]))
                continue;
            //[{"symbol":"BTCUSDT","open":"100","close":"200"},{"symbol":"ETHUSDT","open":"100","close":"200"}]
            vector< map<string,string> > allkinfo;
            allkinfo.push_back(kinfoA);
            allkinfo.push_back(kinfoB);
            string kinforesult = ServerConf::Instance()->GetJsonFromVectorMap(allkinfo);
            Save(3,orderinfo["f_id"],kinforesult);
        }
    }
    return true;
}
bool CTaskTimerThread::Save(const int cmd,const string& id,const string& result)
{
	MySqlServerOperate operate(&m_dbcnn,NULL);    
    ostringstream os;
    os<<"CALL sp_game_update("<<cmd<<","<<id<<",'"<<operate.Escape(result)<<"');";
	if (!operate.Exec(os.str()))
	{
		AC_ERROR("Exec Sql errno:%d,errmsg:%s sql:%s.",operate.GetLastErrorCode(),operate.GetLastErrorInfo().c_str(),os.str().c_str());
		return false;
	}
    AC_INFO("exec sql:%s",os.str().data());
    return true;
}
bool CTaskTimerThread::GetUpDown(map<string,string>& kinfo,const string& symbol,const string& exchangetype,const string& url)
{//https://data-api.binance.vision/api/v3/klines?symbol=BTCUSDT&interval=1m&startTime=&endTime=
/*
https://binance-docs.github.io/apidocs/spot/cn/#k
[
  [
    1499040000000,      // k线开盘时间
    "0.01634790",       // 开盘价
    "0.80000000",       // 最高价
    "0.01575800",       // 最低价
    "0.01577100",       // 收盘价(当前K线未结束的即为最新价)
    "148976.11427815",  // 成交量
    1499644799999,      // k线收盘时间
    "2434.19055334",    // 成交额
    308,                // 成交笔数
    "1756.87402397",    // 主动买入成交量
    "28.46694368",      // 主动买入成交额
    "17928899.62484339" // 请忽略该参数
  ]
]
 */
    string result;
    HttpClientCurl tmp;
    if(0 != tmp.HttpGet(url,result) || result == "")
        return false;
    MySqlServerOperate operate(&m_dbcnn,NULL);
    ostringstream os;
    os<<"CALL sp_game_update("<<100<<","<<exchangetype<<",'"<<operate.Escape(result)<<"');";
    vector<string> alldata;
    if(false == ServerConf::Instance()->GetDataFromDb(alldata,os.str(),&m_dbcnn) || alldata.size() != 2)
        return false;
    //计算涨跌幅
    kinfo["symbol"] = symbol;
    kinfo["open"] = alldata[0];
    kinfo["close"] = alldata[1];
    //kinfo["updown"] = ServerConf::Instance()->ToStr((atof(kinfo["close"].data()) - atof(kinfo["open"].data()))/ atof(kinfo["open"].data()),4);
    return true;
}