const { ethers, artifacts, network, run } = require("hardhat");
const utils = require("./utils");
const properties = utils.getJson("./config/config.json");

async function main() {
    const [deployer] = await ethers.getSigners();
    
    console.log("---------------------all start-------------------------");
    var contractExec = "ProxyAdmin";
    await run(`verify:verify`, {address: properties[contractExec].address,constructorArguments: []});

    contractExec = "MultiSig";
    await run(`verify:verify`, {address: properties[contractExec].addressImpl,constructorArguments: []});

    var contractABI = await artifacts.readArtifact(contractExec);
    var contractInterface = new ethers.utils.Interface(contractABI.abi);
    var initializeData = contractInterface.encodeFunctionData("initialize",[deployer.address,properties[contractExec].owners]);
    await run(`verify:verify`, {address: properties[contractExec].address,constructorArguments: [properties[contractExec].addressImpl,properties.ProxyAdmin.address,initializeData]});

    contractExec = "ArmToken";
    await run(`verify:verify`, {address: properties[contractExec].addressImpl,constructorArguments: []});

    contractABI = await artifacts.readArtifact(contractExec);
    contractInterface = new ethers.utils.Interface(contractABI.abi);
    initializeData = contractInterface.encodeFunctionData("initialize",[properties["MultiSig"].address,properties[contractExec].name,properties[contractExec].symbol]);
    await run(`verify:verify`, {address: properties[contractExec].address,constructorArguments: [properties[contractExec].addressImpl,properties.ProxyAdmin.address,initializeData]});
    
    console.log("---------------------all finished----------------------");
}

main()
    .then(() => process.exit(0))
    .catch(error => {
        console.error(error);
        process.exit(1);
    });