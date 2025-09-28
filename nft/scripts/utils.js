const fs = require('fs');

function writeFileSync(filename, content) {
    fs.writeFileSync(filename, content);
}

function readFileSync(filename) {
    let rawdata = fs.readFileSync(filename, "utf-8");
    return rawdata;
}

function getJson(filename) {
    let rawdata = readFileSync(filename);
    let json = JSON.parse(rawdata);
    return json;
}

module.exports = {
    writeFileSync,
    readFileSync,
    getJson
}