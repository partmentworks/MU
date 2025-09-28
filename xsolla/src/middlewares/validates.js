

// 中间件：验证 id 必须有效
async function ValidateId(ctx, next) {
    const { id } = ctx.params;
    if (!id || isNaN(id)) {
        ctx.status = 400;
        ctx.body = {
        status: false,
        message: '用户ID不能为空且必须是数字'
        };
        return;
    }
    await next();
}

/**
 * 通用中间件：检查请求体里至少一个字段有值
 * @param {Array<string>} fields - 需要校验的字段
 * @returns {Function} - Koa 中间件
 */
function RequireAtLeastOneField(fields) {
    return async (ctx, next) => {
        const data = ctx.request.body || {};

        const hasOne = fields.some(field => {
            const value = data[field];
            return value !== undefined && value !== null && value !== '';
        });

        if (!hasOne) {
            ctx.status = 400;
            ctx.body = {
                status: false,
                message: `至少要提供一个要更新的字段 (${fields.join(', ')})`
            };
            return;
        }

        await next();
    };
}

module.exports = {
    ValidateId,
    RequireAtLeastOneField
};