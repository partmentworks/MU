#pragma once

#include "yt/network/dataprocessor.h"
#include "yt/util/protocolstream.h"
#include <yt/log/log.h>
#include "yt/network/netproxy.h"
#include "yt/util/md5.h"
#include "yt/util/tss.h"
#include "mysqlserverstream.h"
#include "web3c.h"
#include "httpprotocol.h"
#include "serverconf.h"
#include "commoninfo.h"
#include <curlhttp.h>
/*
GET:
http://47.236.97.226:7845/api/test?name=a
http://47.236.97.226:7845/api/testcall?url=http://47.236.97.226:7845/api/test?name=a
http://47.236.97.226:7845/dapi/test?name=a
curl "http://47.236.97.226:7845/api/test?name=a"
curl "http://47.236.97.226:7845/dapi/test?name=a"
POST:
curl -X POST "http://47.236.97.226:7845/api/test" -H "Content-Type: application/json" --data '{"name":"a"}'
curl -X POST "http://47.236.97.226:7845/dapi/test" -H "Content-Type: application/json" --data '{"name":"a"}'
*/
using namespace std;
using namespace yt;
class MyClientDataProcessor : public DataProcessor
{
public:
	MyClientDataProcessor(){  };
	virtual ~MyClientDataProcessor(){}
	virtual int Process(const char *inbuf,size_t inbuflen,string &outbuf,int clientid);
private:
    int ProcessRequest(CRequestHeader& pReqHeader);
	int Test(CRequestHeader& pReqHeader);
	int TestCall(CRequestHeader& pReqHeader);
	int DoDBSql(CRequestHeader& pReqHeader);
	int QueryTokenID(CRequestHeader& pReqHeader);//查询nft的属性信息
	int NotifyLogin(CRequestHeader& pReqHeader);//privy登录成功，保存用户信息，并通知游戏系统
	int SaveLoginKey(CRequestHeader& pReqHeader);//保存用户privy登录key,方便后续调用接口，需要定时续命
	int NotifyDeposit(CRequestHeader& pReqHeader);//xsolla充值成功，保存充值记录，通知游戏系统
	int MakeDepositOrder(CRequestHeader& pReqHeader);//创建xsolla充值订单
	int QueryDepositOrder(CRequestHeader& pReqHeader);//查询xsolla充值订单
	int NotifyTransferIn(CRequestHeader& pReqHeader);//区块链转入通知，保存充值记录，通知游戏系统
	int MakeTransferInOrder(CRequestHeader& pReqHeader);//创建nowpayments充币订单
	int QueryTransferInOrder(CRequestHeader& pReqHeader);//查询nowpayments充币订单
	int NotifyTransferOut(CRequestHeader& pReqHeader);//区块链转出通知，保存充值记录，通知游戏系统
	int MakeTransferOutOrder(CRequestHeader& pReqHeader);//创建提币订单 需要多签
	int QueryTransferOutOrder(CRequestHeader& pReqHeader);//查询提币订单
	int MakeNFTMint(CRequestHeader& pReqHeader);//铸造NFT  需要多签
	int MakeNFTUpgrade(CRequestHeader& pReqHeader);//升级NFT  需要多签
	int MakeNFTTrade(CRequestHeader& pReqHeader);//买卖NFT 需要多签
	int MakeNFTTransfer(CRequestHeader& pReqHeader);//转移NFT 需要多签
	int MakeNFTBurn(CRequestHeader& pReqHeader);//销毁NFT 需要多签
};
