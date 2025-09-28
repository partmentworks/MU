// SPDX-License-Identifier: BSD-3-Clause
pragma solidity ^0.8.0;

import "@openzeppelin/contracts-upgradeable/token/ERC1155/extensions/ERC1155BurnableUpgradeable.sol";
import "@openzeppelin/contracts-upgradeable/token/ERC1155/extensions/ERC1155PausableUpgradeable.sol";
import "@openzeppelin/contracts-upgradeable/token/ERC1155/extensions/ERC1155SupplyUpgradeable.sol";
import "@openzeppelin/contracts-upgradeable/token/ERC1155/extensions/ERC1155URIStorageUpgradeable.sol";
import "@openzeppelin/contracts-upgradeable/access/OwnableUpgradeable.sol";

contract ArmToken is ERC1155BurnableUpgradeable,ERC1155PausableUpgradeable,ERC1155SupplyUpgradeable,ERC1155URIStorageUpgradeable,OwnableUpgradeable {

    constructor() initializer {}
    string public name;
    string public symbol;

    function initialize(address owner_,string memory name_, string memory symbol_) external initializer {
        _transferOwnership(owner_);
        __ERC1155Burnable_init();
        __ERC1155Pausable_init();
        __ERC1155Supply_init();
        __ERC1155URIStorage_init();
        name = name_;
        symbol = symbol_;
    }

    function mint(address to, uint256 id, uint256 value) external onlyOwner {
        _mint(to, id, value, "");
    }

    function mintBatch(address to, uint256[] memory ids, uint256[] memory values) external onlyOwner {
        _mintBatch(to, ids, values, "");
    }

    function upgradeID(address from, uint256 idFrom, uint256 valueFrom, uint256 idTo, uint256 valueTo) external onlyOwner {
        _burn(from, idFrom, valueFrom);
        _mint(from, idTo, valueTo, "");
    }

    function upgradeIDBatch(address from, uint256[] memory idFroms, uint256[] memory valueFroms, uint256[] memory idTos, uint256[] memory valueTos) external onlyOwner {
        _burnBatch(from, idFroms, valueFroms);
        _mintBatch(from, idTos, valueTos, "");
    }

    function trade(address from, address to, uint256 id, uint256 value) external onlyOwner {
        _safeTransferFrom(from, to, id, value, "");
    }

    function tradeBatch(address from, address to, uint256[] memory ids, uint256[] memory values) external onlyOwner {
        _safeBatchTransferFrom(from, to, ids, values, "");
    }

    function uri(uint256 tokenId) public view virtual override(ERC1155Upgradeable, ERC1155URIStorageUpgradeable) returns (string memory) {
        return super.uri(tokenId);
    }

    function _beforeTokenTransfer(
        address operator,
        address from,
        address to,
        uint256[] memory ids,
        uint256[] memory amounts,
        bytes memory data
    ) internal virtual override(ERC1155Upgradeable,ERC1155PausableUpgradeable,ERC1155SupplyUpgradeable) {
        super._beforeTokenTransfer(operator, from, to, ids, amounts, data);
    }
}