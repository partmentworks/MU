const { ethers, artifacts } = require("hardhat");
const utils = require("./utils");

async function upgradeContract(deployer,properties,contractExec){
  const contractObject = await ethers.getContractFactory(contractExec);
  const contractDeploy = await contractObject.deploy();
  await contractDeploy.deployed();
  console.log("*****",contractExec," upgrade hash:", contractDeploy.deployTransaction.hash,"address:", contractDeploy.address);
  properties[contractExec].addressImpl = contractDeploy.address;
  propertiesContent = JSON.stringify(properties, null, "\t");
  utils.writeFileSync(properties.contractParams, propertiesContent);

  var proxyAdminContract = await ethers.getContractAt("ProxyAdmin", properties.ProxyAdmin.address, deployer);
  const upgrade = await proxyAdminContract.upgrade(properties[contractExec].address,contractDeploy.address);
  await ethers.provider.waitForTransaction(upgrade.hash);
}
async function main() {
    const [deployer] = await ethers.getSigners();
    const properties = utils.getJson("./config/config.json");

    console.log("---------------------all start-------------------------");
    await upgradeContract(deployer,properties,"ArmToken");
    console.log("---------------------all finished----------------------");
}

main()
    .then(() => process.exit(0))
    .catch(error => {
        console.error(error);
        process.exit(1);
    });