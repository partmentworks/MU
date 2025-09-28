const winston = require('winston');
const path = require('path');
const fs = require('fs');
const config = require('../config');

// 日志目录确保存在
if (!fs.existsSync(config.log.dir)) {
  fs.mkdirSync(config.log.dir, { recursive: true });
}

const logger = winston.createLogger({
  level: config.log.level || 'info',
  format: winston.format.combine(
    winston.format.timestamp({ format: 'YYYY-MM-DD HH:mm:ss' }),
    winston.format.printf(
      ({ timestamp, level, message }) =>
        `[${timestamp}] [${level.toUpperCase()}] ${message}`
    )
  ),
  transports: [
    new winston.transports.File({
      filename: path.join(config.log.dir, config.log.errorFile),
      level: 'error',
    }),
    new winston.transports.File({
      filename: path.join(config.log.dir, config.log.appFile),
    }),
  ],
});

// 开发环境输出到控制台
if (process.env.NODE_ENV !== 'production') {
  logger.add(
    new winston.transports.Console({
      format: winston.format.simple(),
    })
  );
}

module.exports = logger;