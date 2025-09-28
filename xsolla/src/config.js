module.exports = {
    port: 30011,
    log: {
        level: 'info',  // 可选值: 'info', 'warn', 'error'
        dir: './logs',
        appFile: 'app.log',
        errorFile: 'error.log',
    },
    xsolla: {
        PAY_API_BASE: 'https://api.xsolla.com',
        STORE_API_BASE: 'https://store.xsolla.com/api',
        MERCHANT_ID: 834243,
        PROJECT_ID: 291690,
        API_KEY: '097c621d91f55533ea0193b5878a5cd7809b89ca',
        COMPANY_API_KEY: 'f59ea5df649b675f216adaac5108beaeae3ef3ad', // 替换为你的大陆API Key
        WEB_HOOK_KEY: 'w9HnLWwwtFHuzOnFZW0nD', // 替换为你的 Webhook Key
    },
    limits: {
        maxConcurrency: 30, // 最大并发请求数
    },
    jwtSecret: 'swjsecret',
    jwtExpiresIn: '12h', // token 有效期
};



