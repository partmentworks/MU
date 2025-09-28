const crypto = require('crypto');
const jwt = require('jsonwebtoken');

const config = require('../config');

// md5加密函数
function md5(str) {
    return crypto.createHash('md5').update(str).digest('hex');
}

// 生成JWT
function generateToken(payload) {
    return jwt.sign(payload, config.jwtSecret, { expiresIn: config.jwtExpiresIn });
}

module.exports = { md5, generateToken };