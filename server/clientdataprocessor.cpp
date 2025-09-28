#include "clientdataprocessor.h"
extern NetProxyQueueThreadsProcess_Thread *g_pNetApp;
struct AllRetInfo
{
public:
	int ret;
	const char *info;
};
const AllRetInfo g_allerr[RESPONSE_ERR_COUNT] =
	{
		{0, "{\"code\":\"0\",\"msg\":\"success\"}"},
		{1, "{\"code\":\"0\",\"msg\":\"success\"}"},
		{-101, "{\"code\":\"-101\",\"msg\":\"Request timeout\"}"},
		{-102, "{\"code\":\"-102\",\"msg\":\"Not support cmd\"}"},
		{-103, "{\"code\":\"-103\",\"msg\":\"Request info error\"}"},
		{-9999, "{\"code\":\"-9999\",\"msg\":\"deal error\"}"},
};
void Clean__tss(void* p)
{
	MySqlServerConnect* dbcnn = (MySqlServerConnect*)p;
	if (dbcnn != NULL)
	{
		delete dbcnn;
		dbcnn = NULL;
	}
};
static TSS gtss_mysqlconnect(Clean__tss);
MySqlServerConnect* GetTSSInfo()
{
	MySqlServerConnect* dbcnn = (MySqlServerConnect*)gtss_mysqlconnect.get();
	if (!dbcnn)
	{
		dbcnn = new (nothrow)MySqlServerConnect;
		if (dbcnn == NULL)
		{
			AC_ERROR("new ThreadTssData error");
			return NULL;
		}
		MysqlInfo& mMysqlInfo = ServerConf::Instance()->m_MysqlInfo;
		if (false == dbcnn->Connect(mMysqlInfo.m_ip.c_str(),mMysqlInfo.m_user.c_str(),mMysqlInfo.m_pwd.c_str(),mMysqlInfo.m_port,mMysqlInfo.m_conntimeout,mMysqlInfo.m_db.c_str(),10,"utf8"))
		{
			AC_ERROR("Connect to Mysql Error");
			delete dbcnn;
			return NULL;
		}
		gtss_mysqlconnect.set((void*)dbcnn);
	}
	return dbcnn;
}
int MyClientDataProcessor::Process(const char *inbuf, size_t inbuflen, string &outbuf, int clientid)
{
	CRequestHeader request;
	request.clientid = clientid;
	if (false == CHttpProtocol::DecodeRequest(request.method,request.path,request.head,request.args,request.body,string(inbuf,inbuflen)))
		return -1;
	request.ziptype = CHttpProtocol::GetZipType(request.head);
	int ret = 0;
	try
	{
		ret = ProcessRequest(request);
		if (1 == ret)
		{
			RUNLOG("request:%s",request.ToString().c_str());
			return 1;
		}
		if (ret == 0 && request.m_outdata.size() == 0)
			request.m_outdata = g_allerr[ret].info;
		if (ret < 0)
			ret = RESPONSE_ERR_DEAL;
	}
	catch (...)
	{
		ret = RESPONSE_ERR_DEAL;
		AC_ERROR("request:%s", request.ToString().c_str());
	}
	if (ret > 1 && ret < RESPONSE_ERR_COUNT)
	{
		request.m_outdata.clear();
		request.m_outdata = g_allerr[ret].info;
		ret = g_allerr[ret].ret;
	}
	int ziptype = 1;
	if(request.ziptype == "gzip")
		ziptype = 2;
	else if(request.ziptype == "deflate")
		ziptype = 3;
	CHttpProtocol::EncodeResponse(outbuf,ret == 0 ? 200 : 500,request.m_outdata,ziptype);
	RUNLOG("request:%s response:%s",request.ToString().c_str(),outbuf.c_str());
	return 0;
}
int MyClientDataProcessor::ProcessRequest(CRequestHeader& request)
{
	int ret = 0;
	if(request.path == "/api/test")
		ret = Test(request);
	else if(request.path == "/api/testcall")
		ret = TestCall(request);
	else if(request.path == "/api/tokenid")
		ret = QueryTokenID(request);
	else if(request.path == "/notify/login")
		ret = NotifyLogin(request);
	else if(request.path == "/api/userkey")
		ret = SaveLoginKey(request);
	else if(request.path == "/notify/deposit")
		ret = NotifyDeposit(request);
	else if(request.path == "/api/deposit")
		ret = MakeDepositOrder(request);
	else if(request.path == "/query/deposit")
		ret = QueryDepositOrder(request);
	else if(request.path == "/notify/transferin")
		ret = NotifyTransferIn(request);
	else if(request.path == "/api/transferin")
		ret = MakeTransferInOrder(request);
	else if(request.path == "/query/transferin")
		ret = QueryTransferInOrder(request);
	else if(request.path == "/notify/transferout")
		ret = NotifyTransferOut(request);
	else if(request.path == "/api/transferout")
		ret = MakeTransferOutOrder(request);
	else if(request.path == "/query/transferout")
		ret = QueryTransferOutOrder(request);
	else if(request.path == "/nft/mint")
		ret = MakeNFTMint(request);
	else if(request.path == "/nft/upgrade")
		ret = MakeNFTUpgrade(request);
	else if(request.path == "/nft/trade")
		ret = MakeNFTTrade(request);
	else if(request.path == "/nft/transfer")
		ret = MakeNFTTransfer(request);
	else if(request.path == "/nft/burn")
		ret = MakeNFTBurn(request);
	else if(request.path.size() > 6 && request.path.substr(0,6) == "/dapi/")
		ret = DoDBSql(request);
	return ret;
}
int MyClientDataProcessor::Test(CRequestHeader& request)
{//http://47.236.97.226:7845/api/test?name=a
	string jsondata = ServerConf::Instance()->GetJsonFromMap(request.args);
	request.m_outdata = "{\"code\":\"0\",\"msg\":\"OK\",\"info\":" + jsondata +"}";
	return 0;
}
int MyClientDataProcessor::TestCall(CRequestHeader& request)
{//http://47.236.97.226:7845/api/testcall?url=http://47.236.97.226:8014/api/quote/snapshot?exchange=CME&market=FUTURES&symbol=AG
	xww::CCurlHttp::Send(request.m_resonsecode,request.m_responsehead,request.m_outdata,request.args["url"]);
	request.m_outdata = "{\"code\":\"0\",\"msg\":\"OK\",\"info\":" + request.m_outdata +"}";
	return 0;
}
int MyClientDataProcessor::DoDBSql(CRequestHeader& pReqHeader)
{//http://47.236.97.226:7845/dapi/test?name=a
	MySqlServerConnect* dbcnn = GetTSSInfo();
	if(dbcnn == NULL)
		return RESPONSE_ERR_DEAL;
	string reqjson;
	if(pReqHeader.method == "GET")
		reqjson = ServerConf::Instance()->GetJsonFromMap(pReqHeader.args);
	else
		reqjson = pReqHeader.body;
	vector<string> alldata;
	MySqlDataSet_Vector mds(&alldata);
	MySqlServerOperate operate(dbcnn, &mds);
	ostringstream os;
	os << "CALL sp_chaingame_exec('"<<operate.Escape(pReqHeader.path.substr(6))<<"','"<<operate.Escape(reqjson)<< "');";
	if (!operate.Exec(os.str()))
	{
		AC_ERROR("Exec Sql error:%s!errno=%d,errmsg=%s.",os.str().c_str(),operate.GetLastErrorCode(),operate.GetLastErrorInfo().c_str());
		return RESPONSE_ERR_DEAL;
	}
	if (!operate.Response())
	{ 
		AC_ERROR("Get Sql returndata error:sql[%s]!errno=%d,errmsg=%s.",os.str().c_str(),operate.GetLastErrorCode(),operate.GetLastErrorInfo().c_str());
		return RESPONSE_ERR_DEAL;
	}
	AC_INFO("sql:%s",os.str().data());
	if(alldata.size() == 1)
		pReqHeader.m_outdata = alldata[0];
	else if(alldata.size() == 3)
	{
		string& privatekey = alldata[0];
		string& contract = alldata[1];
		string& eipinfo = alldata[2];
		string sign = xww::web3c::SignEIP712(privatekey,eipinfo);
	}
	return 0;
}
int MyClientDataProcessor::QueryTokenID(CRequestHeader& pReqHeader)
{
	static map<int,string> tokenid_type = {
		{0,{{"name","red diamond ring"},{"type","woma"}}},
		{1,{{"name","dragon ring"},{"type","woma"}}},
		{2,{{"name","pt gold ring"},{"type","woma"}}},
		{3,{{"name","sibeier necklace"},{"type","woma"}}},
		{4,{{"name","ghost gloves"},{"type","woma"}}},
		{5,{{"name","herat necklace"},{"type","woma"}}},
		{6,{{"name","life necklace"},{"type","woma"}}},
		{7,{{"name","life ring"},{"type","woma"}}},
		{8,{{"name","ghost ring"},{"type","woma"}}},
		{9,{{"name","top ball ring"},{"type","woma"}}},
		{10,{{"name","zibei snail"},{"type","zuma"}}},
		{11,{{"name","power ring"},{"type","zuma"}}},
		{12,{{"name","tt ring"},{"type","zuma"}}},
		{13,{{"name","dragon ring"},{"type","zuma"}}},
		{14,{{"name","Rider Bracelet‌"},{"type","zuma"}}},
		{15,{{"name","three eye Bracelet‌"},{"type","zuma"}}},
		{16,{{"name","evil ring"},{"type","zuma"}}},
		{17,{{"name","green ring"},{"type","zuma"}}},
		{18,{{"name","soul ring"},{"type","zuma"}}},
		{19,{{"name","fa god ring"},{"type","chimoon"}}},
		{20,{{"name","shen zhan ring"},{"type","chimoon"}}},
		{21,{{"name","sky ring"},{"type","chimoon"}}},
		{22,{{"name","fa god Bracelet‌"},{"type","chimoon"}}},
		{23,{{"name","shen zhan Bracelet‌"},{"type","chimoon"}}},
		{24,{{"name","sky Bracelet‌"},{"type","chimoon"}}},
		{25,{{"name","fa god necklace"},{"type","chimoon"}}},
		{26,{{"name","shen zhan necklace"},{"type","chimoon"}}},
		{27,{{"name","sky necklace"},{"type","chimoon"}}}
	};
	static map<int,map<string,string> > level_info = {
		{0, {{"level","0"},{"compose","0"},{"yuanbao","1"},{"computility","0.002"}}},
		{1, {{"level","1"},{"compose","3"},{"yuanbao","100"},{"computility","0.2"}}},
		{2, {{"level","2"},{"compose","3"},{"yuanbao","200"},{"computility","0.4"}}},
		{3, {{"level","3"},{"compose","3"},{"yuanbao","400"},{"computility","0.8"}}},
		{4, {{"level","4"},{"compose","3"},{"yuanbao","800"},{"computility","1.6"}}},
		{5, {{"level","5"},{"compose","3"},{"yuanbao","1600"},{"computility","3.2"}}},
		{6, {{"level","6"},{"compose","3"},{"yuanbao","3200"},{"computility","6.4"}}},
		{7, {{"level","7"},{"compose","3"},{"yuanbao","6400"},{"computility","12.8"}}},
		{8, {{"level","8"},{"compose","3"},{"yuanbao","12800"},{"computility","25.6"}}},
		{9, {{"level","9"},{"compose","3"},{"yuanbao","25600"},{"computility","51.2"}}},
		{10,{{"level","10"},{"compose","3"},{"yuanbao","51200"},{"computility","102.4"}}}
	};
	string tokenid = pReqHeader.args["tokenid"];
	int type = atoi(tokenid.data())/100;
	int level = atoi(tokenid.data())%100;
	map<string,string> allfields;
	allfields = tokenid_type[type];
	allfields += allfields[level];
	pReqHeader.m_outdata = ServerConf::Instance()->GetJsonFromMap(allfields);
	return 0;
}
int MyClientDataProcessor::NotifyLogin(CRequestHeader& pReqHeader)
{//privy登录成功，保存用户信息，并通知游戏系统
	return 0;
}
int MyClientDataProcessor::NotifyDeposit(CRequestHeader& pReqHeader)
{//xsolla充值成功，保存充值记录，通知游戏系统
	return 0;
}
int MyClientDataProcessor::MakeDepositOrder(CRequestHeader& pReqHeader)
{//创建xsolla充值订单
	return 0;
}
int MyClientDataProcessor::QueryDepositOrder(CRequestHeader& pReqHeader)
{//查询xsolla充值订单
	return 0;
}
int MyClientDataProcessor::NotifyTransferIn(CRequestHeader& pReqHeader)
{//区块链转入通知 nowpayments充币成功通知
	return 0;
}
int MyClientDataProcessor::MakeTransferInOrder(CRequestHeader& pReqHeader)
{//创建nowpayments充币订单
	return 0;
}
int MyClientDataProcessor::QueryTransferInOrder(CRequestHeader& pReqHeader)
{//查询nowpayments充币订单
	return 0;
}
int MyClientDataProcessor::NotifyTransferOut(CRequestHeader& pReqHeader)
{//区块链转出通知
	return 0;
}
int MyClientDataProcessor::MakeTransferOutOrder(CRequestHeader& pReqHeader)
{//创建提币订单
	return 0;
}
int MyClientDataProcessor::QueryTransferOutOrder(CRequestHeader& pReqHeader)
{//查询提币订单
	return 0;
}
int MyClientDataProcessor::MakeNFTMint(CRequestHeader& pReqHeader)
{//
	return 0;
}
int MyClientDataProcessor::MakeNFTUpgrade(CRequestHeader& pReqHeader)
{//
	return 0;
}
int MyClientDataProcessor::MakeNFTTrade(CRequestHeader& pReqHeader)
{//
	return 0;
}
int MyClientDataProcessor::MakeNFTTransfer(CRequestHeader& pReqHeader)
{//
	return 0;
}
int MyClientDataProcessor::MakeNFTBurn(CRequestHeader& pReqHeader)
{//
	return 0;
}