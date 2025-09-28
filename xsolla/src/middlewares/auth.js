const jwt = require('jsonwebtoken');
const config = require('../config');

module.exports = async (ctx, next) => {
    const authHeader = ctx.headers['authorization'];

    if (!authHeader || !authHeader.startsWith('Bearer ')) {
        ctx.status = 401;
        ctx.body = { status: false, message: '未登录或Token缺失' };
        return;
    }

    const token = authHeader.replace('Bearer ', '');

    try {
        const decoded = jwt.verify(token, config.jwtSecret);
        ctx.state.user = decoded; // 可供后续接口使用
        await next();
    } catch (err) {
        ctx.status = 401;
        ctx.body = { status: false, message: 'Token无效或已过期' };
    }
};
