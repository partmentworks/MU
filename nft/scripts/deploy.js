const { ethers, artifacts } = require("hardhat");
const utils = require("./utils");
async function deployContract(properties,contractExec,addrName,contractDeploy){
    await contractDeploy.deployed();
    console.log("*****",contractExec," deploy hash:", contractDeploy.deployTransaction.hash,addrName,":", contractDeploy.address);
    properties[contractExec][addrName] = contractDeploy.address;
    propertiesContent = JSON.stringify(properties, null, "\t");
    utils.writeFileSync(properties.contractParams, propertiesContent);
}
async function main() {
    const [deployer] = await ethers.getSigners();
    const properties = utils.getJson("./config/config.json");

    console.log("---------------------all start-------------------------");
    var contractObject = await ethers.getContractFactory("ProxyAdmin");
    var contractDeploy = await contractObject.deploy();
    await deployContract(properties,"ProxyAdmin","address",contractDeploy);

    var contractExec = "MultiSig";
    contractObject = await ethers.getContractFactory(contractExec);
    contractDeploy = await contractObject.deploy();
    await deployContract(properties,contractExec,"addressImpl",contractDeploy);

    var contractABI = await artifacts.readArtifact(contractExec);
    var contractInterface = new ethers.utils.Interface(contractABI.abi);
    var initializeData = contractInterface.encodeFunctionData("initialize",[deployer.address,properties[contractExec].owners]);
    contractObject = await ethers.getContractFactory("TransparentUpgradeableProxy");
    contractDeploy = await contractObject.deploy(properties[contractExec].addressImpl,properties.ProxyAdmin.address,initializeData);
    await deployContract(properties,contractExec,"address",contractDeploy);

    contractExec = "ArmToken";
    contractObject = await ethers.getContractFactory(contractExec);
    contractDeploy = await contractObject.deploy();
    await deployContract(properties,contractExec,"addressImpl",contractDeploy);

    contractABI = await artifacts.readArtifact(contractExec);
    contractInterface = new ethers.utils.Interface(contractABI.abi);
    initializeData = contractInterface.encodeFunctionData("initialize",[properties.MultiSig.address,properties[contractExec].name,properties[contractExec].symbol]);
    contractObject = await ethers.getContractFactory("TransparentUpgradeableProxy");
    contractDeploy = await contractObject.deploy(properties[contractExec].addressImpl,properties.ProxyAdmin.address,initializeData);
    await deployContract(properties,contractExec,"address",contractDeploy);
    console.log("---------------------all finished----------------------");
}

main()
    .then(() => process.exit(0))
    .catch(error => {
        console.error(error);
        process.exit(1);
    });
