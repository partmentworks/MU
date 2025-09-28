#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <stdlib.h>
#include <memory>
#include <new>
#include <fcntl.h>
#include <memory>   //for std::auto_ptr
#include "yt/log/ostreamlogger.h"
#include "yt/log/log.h"
#include "yt/log/datefilelogger.h"
#include "yt/network/alarmproxythread.h"
#include "clientdataprocessor.h"
#include "querydatadecoder.h"
#include "serverconf.h"
#include "web3c.h"
#include "curlhttp.h"
using namespace std;
using namespace yt;

void InitMain(int argc, char** argv, bool& isdaemon);
void prog_exit(int signo);
char g_configfilename[128] = { 0 };
NetProxyQueueThreadsProcess_Thread* g_pNetApp = NULL;
int main(int argc, char **argv)
{
    bool isdaemon = false;
    InitMain(argc,argv,isdaemon);

    auto_ptr<OStreamLogger> stdoutlog(new(nothrow) OStreamLogger(std::cout));
    AC_SET_DEFAULT_LOGGER(stdoutlog.get());
    ServerConf* sconf = ServerConf::Instance();
    if(sconf->Read(g_configfilename) == false)
    {
        AC_ERROR("read login conf failed, filename:%s!",g_configfilename);
        return 0;
    }
    DateFileLogger *runlog = NULL;
    DateFileLogger *errlog = NULL;
    DateFileLogger *infolog = NULL;
    if(isdaemon)
    {
        runlog = new(nothrow) DateFileLogger(string(sconf->m_basic.m_logdir) + sconf->m_basic.m_logprefix + ".run");
        errlog = new(nothrow) DateFileLogger(string(sconf->m_basic.m_logdir) + sconf->m_basic.m_logprefix + ".error");
        infolog = new(nothrow) DateFileLogger(string(sconf->m_basic.m_logdir) + sconf->m_basic.m_logprefix + ".sys");
        AC_SET_DEFAULT_LOGGER(infolog);
        AC_SET_LOGGER(yt::LP_USER1,runlog);
        AC_SET_LOGGER(yt::LP_ERROR,errlog);
    }
    auto_ptr<DateFileLogger> g1(runlog);
    auto_ptr<DateFileLogger> g2(errlog);
    auto_ptr<DateFileLogger> g3(infolog);
    QueryDataDecoder querydatadecoder;
	AlarmProxyThread mAlarmThread(sconf->m_basic.m_queryhost.c_str(),sconf->m_basic.m_queryport,5,30,4096,65535,&querydatadecoder);
	if(!mAlarmThread.Init())
	{
	    AC_ERROR("init alarm proxy thread error");
	    return 0;
	}
	if(mAlarmThread.StartAlarmThread() != 0)
	{
	    AC_ERROR("start alarm thread error");
	    return 0;
	}
    AC_INFO("query %s:%d start", sconf->m_basic.m_queryhost.c_str(), sconf->m_basic.m_queryport);
	xww::web3c::init(sconf->m_basic.m_abidir);
	xww::CCurlHttp::Init();
    MyClientDataProcessor process;
	DataDecoder_Q ddd(sconf->m_client.m_maxoneinpacklen,PROTOCOLTYPE_HTTP,HEADER_LEN_4);
	NetProxyQueueThreadsProcess_Thread pushNetapp(sconf->m_client.m_ip.c_str(),
                                                sconf->m_client.m_port,
                                                sconf->m_client.m_maxclientcount,
                                                sconf->m_client.m_conntimeout,
                                                sconf->m_client.m_maxoneinpacklen,
                                                sconf->m_client.m_maxoutpacklen,
                                                &process,
                                                sconf->m_client.m_threadcount,
                                                &ddd);
	g_pNetApp = &pushNetapp;
	pushNetapp.StartThread();
	pushNetapp.Join();
	g_pNetApp = NULL;
	xww::CCurlHttp::UnInit();
    mAlarmThread.Stop();
	mAlarmThread.Join();
	return 0;
}

void InitMain(int argc, char **argv, bool& isdaemon)
{
	int ch;
	while ((ch = getopt(argc, argv, "f:d")) != -1)
    {
		switch(ch)
		{
		case 'f':
			strncpy(g_configfilename, optarg, sizeof(g_configfilename));
			break;
		case 'd':
			isdaemon = true;
			break;
		}
	}
	if (strlen(g_configfilename) == 0)
		sprintf(g_configfilename, "./%s.xml","cfg");
	if (isdaemon)
    {
		int pid;
		signal(SIGCHLD, SIG_IGN);
		pid = fork();
		if (pid < 0) 
        {
			perror("fork");
			exit(-1);
		}
        //父进程退出，子进程独立运行
		else if (pid > 0) {
			exit(0);
		}
		printf("%s start success configfile:%s processid:%d\n",ServerConf::Instance()->m_servtype.data(),g_configfilename,getpid());
		setsid();
		int fd;
		fd = open("/dev/null", O_RDWR, 0);
		if (fd != -1)
        {
			dup2(fd, STDIN_FILENO);
			dup2(fd, STDOUT_FILENO);
			dup2(fd, STDERR_FILENO);
		}
		if (fd > 2)
			close(fd);
	}
	//设置信号处理
	signal(SIGCHLD, SIG_DFL);
	signal(SIGPIPE, SIG_IGN);
	signal(SIGINT, prog_exit);
	signal(SIGKILL, prog_exit);
	signal(SIGTERM, prog_exit);
}
void prog_exit(int /*signo*/)
{
	signal(SIGINT, SIG_IGN);
	signal(SIGKILL, SIG_IGN);
	signal(SIGTERM, SIG_IGN);
    if (g_pNetApp != NULL)
        g_pNetApp->Stop();
}
