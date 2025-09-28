const logger = require('../utils/logger');
const config = require('../config');

// 最大并发数限制
const MAX_CONCURRENCY = config.limits.maxConcurrency || 10;
let currentConcurrency = 0;

module.exports = async (ctx, next) => {
  if (currentConcurrency >= MAX_CONCURRENCY) {
    logger.warn(`[limit] Too many concurrent requests: ${currentConcurrency}`);
    ctx.status = 503;
    ctx.body = { status: false, message: 'The network is busy. Please try again later.' };
    return;
  }

  currentConcurrency++;

  try {
    await next();
  } finally {
    currentConcurrency--;
  }
};
