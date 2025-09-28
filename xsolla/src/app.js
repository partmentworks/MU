const Koa = require('koa');
const bodyParser = require('koa-bodyparser');
const cors = require('@koa/cors');

const logger = require('./utils/logger');
const config = require('./config')

// 引入路由 - 注意：这里的路径需要根据实际项目结构调整
const XsollaRoutes = require('./controller/xsolla');
const WebhookRoutes = require('./controller/webhook');

const app = new Koa();

// 全局异常捕获中间件（优先注册）
app.use(async (ctx, next) => {
    try {
        await next();
    } catch (err) {
        ctx.status = err.status || 500;
        ctx.body = {
            status: false,
            message: err.message || '服务器内部错误',
        };
        
        logger.error(`全局异常: ${err.stack || err.message}`);
    }
});

// cors
app.use(cors({
    origin: ctx => ctx.request.header.origin || '', // 动态返回请求方域名
    credentials: true, // 允许带 cookies / Authorization header
    allowHeaders: ['Content-Type', 'Authorization'],
}));

// 中间件
app.use(bodyParser());

// 路由注册
app.use(XsollaRoutes.routes()).use(XsollaRoutes.allowedMethods());
app.use(WebhookRoutes.routes()).use(WebhookRoutes.allowedMethods());


// 启动服务
async function startServer() {
    try {
        logger.info(`正在启动Node服务...`);
        
        // 启动 Koa 服务
        app.listen(config.port, () => {
            logger.info(`Server running at http://localhost:${config.port}`);
        });

    } catch (err) {
        
        logger.error(`Server start failed: ${err.stack || err.message}`);
        process.exit(1);
    }
}

// 监听 SIGINT 信号，关闭 MySQL 连接
// process.on('SIGINT', async () => {
//     logger.info('Closing connection...');
// });

startServer();
