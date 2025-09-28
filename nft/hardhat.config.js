require('dotenv').config()
require("@nomicfoundation/hardhat-toolbox");

module.exports = {
	solidity: {
		compilers: [{
			version: "0.8.17",
			settings: {
				optimizer: {
					enabled: true,
					runs: 200
				}
			},
		}]
	},
	networks: {
		deploy_network: {
			url: process.env.CHAIN_RPC,
			chainId: +process.env.CHAIN_ID,
			gasPrice: 'auto',
			accounts: [process.env.DEPLOYER]
		}
	},
	etherscan: {
		apiKey: process.env.EXPLORE_API_KEY,
		customChains: [
            {
                network: "deploy_network",
                chainId: +process.env.CHAIN_ID,
                urls: {
                    apiURL: process.env.EXPLORE_API_URL
                }
            }
		]
	},	
};