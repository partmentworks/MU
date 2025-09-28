const Router = require('@koa/router');
const axios = require('axios');
const logger = require('../utils/logger');
const config = require('../config');

const router = new Router({ prefix: '/webhook' });

const { STORE_API_BASE, MERCHANT_ID, PROJECT_ID, API_KEY } = config.xsolla;

router.post('/callback', async (ctx) => {
    const { notification_type, user } = ctx.request.body;
    console.log('webhook', ctx.request.body);
    if (notification_type === "user_validation") {
        // 判断用户是否合法[测试]
        if (user?.id === "user123") {
            ctx.body = {
                user: {
                    id: { value: user.id },
                    name: { value: "lonumb" },
                    email: { value: "lonumb@gmail.com" },
                },
            };
            ctx.status = 200;
            console.log("返回用户合法");
        } else {
            ctx.status = 400; // 用户无效
            ctx.body = { error: "Invalid user" };
        }
    } else {
        // 其他通知类型直接返回 200
        ctx.status = 200;
    }
    
});

module.exports = router;


