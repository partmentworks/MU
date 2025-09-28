const ratelimit = require('koa-ratelimit');

const db = new Map();

const loginRateLimit = ratelimit({
  driver: 'memory',
  db,
  duration: 60 * 1000, // 每 1 分钟
  errorMessage: { status: false, message: '登录太频繁，请稍后再试' },
  id: (ctx) => ctx.ip, // 按 IP 限制
  max: 10, // 每分钟最多 10 次登录
});

module.exports = loginRateLimit;
