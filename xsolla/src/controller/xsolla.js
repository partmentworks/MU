const Router = require('@koa/router');
const axios = require('axios');
const logger = require('../utils/logger');
const config = require('../config');

const router = new Router({ prefix: '/api/xsolla' });

const { PAY_API_BASE, STORE_API_BASE, MERCHANT_ID, PROJECT_ID, API_KEY, COMPANY_API_KEY } = config.xsolla;

// 获取访问令牌
router.get('/token/:userId', async (ctx) => {

    const { userId } = ctx.params;

    if (!userId) {
        ctx.status = 400;
        ctx.body = { status: false, message: '用户ID不能为空' };
        return;
    }

    try {

        const url = `${PAY_API_BASE}/merchant/v2/merchants/${MERCHANT_ID}/token`;

        const payload = {
            user: {
                id: { value: userId || "user123" },
                name: { value: "lonumb" },
                email: { value: "lonumb@gmail.com" }
            },
            settings: {
                project_id: PROJECT_ID,
                currency: "USD",
                language: "en",
                mode: "sandbox",
                ui: {

                }
            }
        }

        const auth = {
            username: MERCHANT_ID,
            password: API_KEY,
        };

        const response = await axios.post(url, payload, { auth });

        if ([200, 201].includes(response.status) && response.data) {
            ctx.status = 200;
            ctx.body = {
                status: true,
                data: response.data,
            };
        } else {
            ctx.status = response.status || 500;
            ctx.body = {
                status: false,
                message: response.data || "未知错误",
            };
            logger.error(`获取Xsolla令牌失败: ${JSON.stringify(response.data || {})}`);
        }
    } catch (error) {
        console.log(error);
        ctx.status = error.response?.status || 500;
        ctx.body = {
            other: true,
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});

// 获取支付令牌
router.post('/payment/token', async (ctx) => {

    const { userId, amount, customRedirect } = ctx.request.body;

    const url = `${STORE_API_BASE}/v2/project/${PROJECT_ID}/admin/payment/token`;
    const payload = {
        sandbox: true,
        purchase: {
            items: [
                {
                    quantity: parseInt(amount) || 1, // 类型：int
                    sku: "sku_1"
                }
            ]
        },
        settings: {
            // mode: "sandbox",
            // project_id: PROJECT_ID,
            currency: "CNY",
            // external_id: "AABBCCDD01",
            language: "cn",
            // payment_method: 1380,
            return_url: customRedirect || "http://localhost:5173/top-up",
            // ui: {
            //     theme: "63295aab2e47fab76f7708e3"
            // }
        },
        user: {
            id: { value: userId || "user123" },
            name: { value: "lonumb" },
            email: { value: "lonumb@gmail.com" }
        },
    }

    const option = {
        headers: {
            'Content-Type': 'application/json',
            Authorization: 'Basic ' + Buffer.from(`${MERCHANT_ID}:${API_KEY}`).toString('base64')
        }
    }

    try {
        const response = await axios.post(url, payload, option);

        if ([200, 201].includes(response.status) && response.data) {
            ctx.body = {
                status: true,
                data: response.data,
            };
            console.log(response.data)
        } else {
            ctx.status = response.status || 500;
            ctx.body = {
                status: false,
                message: response.data || "未知错误",
            };
            logger.error(`获取Xsolla令牌失败: ${JSON.stringify(response.data || {})}`);
        }
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
        console.log(error)
    }

});

// 退款接口
router.get('/refund/:transactionId', async (ctx) => {
    const { transactionId } = ctx.params;

    if (!transactionId) {
        ctx.status = 400;
        ctx.body = { status: false, message: '交易ID不能为空' };
        return;
    }
    const url = `${PAY_API_BASE}/merchant/v2/merchants/${MERCHANT_ID}/reports/transactions/${transactionId}/refund`;

    // 退款描述，官方文档要求必须有 description
    const payload = {
        description: 'test refund request',
        email: "lonumb@gmail.com",
    };

    // Basic Auth 正确写法
    const option = {
        headers: {
            'Content-Type': 'application/json',
            'Authorization': `Basic ${Buffer.from(`${MERCHANT_ID}:${COMPANY_API_KEY}`).toString('base64')}`
        }
    };

    try {
        const response = await axios.put(url, payload, option);
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        console.log(error)
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
}); 

// 查询交易列表
router.get('/transactions/:userId', async (ctx) => {
    const { userId } = ctx.params;


    const query = new URLSearchParams({
        user_id: userId || "",
        // datetime_from: '2025-01-01',
        // datetime_to: '2025-12-30',
    }).toString();

    const url = `${PAY_API_BASE}/merchant/v2/merchants/${MERCHANT_ID}/reports/transactions/search.json?${query}`;

    const option = {
        headers: {
            'Content-Type': 'application/json',
            'Authorization': `Basic ${Buffer.from(`${MERCHANT_ID}:${COMPANY_API_KEY}`).toString('base64')}`
        }
    };

    try {
        const response = await axios.get(url, option);
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});

// 查询交易
router.get('/transaction/:transactionId', async (ctx) => {
    const { transactionId } = ctx.params;

    if (!transactionId) {
        ctx.status = 400;
        ctx.body = { status: false, message: '交易ID不能为空' };
        return;
    }

    const query = new URLSearchParams({
        transaction_id: transactionId
    }).toString();

    const url = `${PAY_API_BASE}/merchant/v2/merchants/${MERCHANT_ID}/reports/transactions/simple_search?${query}`;

    const option = {
        headers: {
            'Content-Type': 'application/json',
            'Authorization': `Basic ${Buffer.from(`${MERCHANT_ID}:${COMPANY_API_KEY}`).toString('base64')}`
        }
    };

    try {
        const response = await axios.get(url, option);
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});

// 商品组接口
router.get('/items/groups', async (ctx) => {
    
    const url = `${STORE_API_BASE}/v2/project/${PROJECT_ID}/items/groups`;

    const query = {
        project_id: PROJECT_ID,
        locale: 'en',
        country: 'US',
        promo_code: 'WINTER2021',
    };

    try {
        const response = await axios.get(url, { params: query });
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});

// 所有商品接口
router.get('/items/all', async (ctx) => {
    
    const url = `${STORE_API_BASE}/v2/project/${PROJECT_ID}/items/virtual_items/all`;

    const query = {
        locale: 'en',
        promo_code: 'WINTER2021',
        // limit: '50',
        // offset: '0',
        // 'additional_fields[]': 'media_list',
        // country: 'US',
        // show_inactive_time_limited_items: '0'
    };

    try {
        const response = await axios.get(url, { params: query });
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});

// 所有商品接口分页
router.get('/items', async (ctx) => {
    
    const url = `${STORE_API_BASE}/v2/project/${PROJECT_ID}/items/virtual_items`;

    const query = {
        locale: 'en',
        promo_code: 'WINTER2021',
        limit: '50',
        offset: '0',
        'additional_fields[]': 'media_list',
        country: 'US',
        show_inactive_time_limited_items: '0'
    };

    try {
        const response = await axios.get(url, { params: query });
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});

// 根据 SKU 获取商品详情
router.get('/item/:sku', async (ctx) => {
    
    const { sku } = ctx.params;

    const url = `${STORE_API_BASE}/v2/project/${PROJECT_ID}/items/virtual_items/sku/${sku}`;

    const query = {
        locale: 'en',
        country: 'US',
        'additional_fields[]': 'media_list',
        show_inactive_time_limited_items: '0'
    };

    try {
        const response = await axios.get(url, { params: query });
        ctx.body = { status: true, data: response.data };
    } catch (error) {
        ctx.status = error.response?.status || 500;
        ctx.body = {
            status: false,
            message: error.response?.data || '调用Xsolla API失败',
        };
        logger.error(`调用Xsolla API失败: ${error.response?.data?.errorMessage || error.message}`);
    }
});


module.exports = router;


