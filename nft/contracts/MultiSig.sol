// SPDX-License-Identifier: BSL-1.1
pragma solidity ^0.8.0;

import "@openzeppelin/contracts/utils/Address.sol";
import "@openzeppelin/contracts/utils/cryptography/ECDSA.sol";
import "@openzeppelin/contracts/utils/structs/EnumerableSet.sol";
import "@openzeppelin/contracts/token/ERC20/utils/SafeERC20.sol";
import "@openzeppelin/contracts-upgradeable/access/OwnableUpgradeable.sol";

contract MultiSig is OwnableUpgradeable {
    using ECDSA for bytes32;
    using Address for address;
    using EnumerableSet for EnumerableSet.AddressSet;
    using SafeERC20 for IERC20;

    bytes32 public constant EXECUTE_TYPEHASH = 0xea2b786765a2a3866619afc64bfb36f8668e4c2afac960ba57000f6a29c79d60;

    bytes32 public DOMAIN_SEPARATOR;

    EnumerableSet.AddressSet private _owners;

    mapping(uint256 => bool) public isExecuted;

    event Executed(uint256 indexed id, address[] targes, bytes[] datas);

    modifier onlyMultiSigOwner() {
        require(_owners.contains(msg.sender), "caller isn't owner");
        _;
    }

    constructor() initializer {}

    function initialize(address owner_,address[] memory owners_) external initializer {
        _transferOwnership(owner_);
        _addOwner(owners_);
        uint256 chainId;

        assembly {
            chainId := chainid()
        }

        DOMAIN_SEPARATOR = keccak256(abi.encode(
            keccak256("EIP712Domain(string name,string version,uint256 chainId,address verifyingContract)"),
            keccak256(bytes("MultiSig")),
            keccak256(bytes("1")),
            chainId,
            address(this)
        ));
    }

    function hashTypeData(uint256 id, address[] memory targets, bytes[] memory datas, uint256 deadline) public view returns (bytes32 digest) {
        bytes32[] memory hashedDatas = new bytes32[](datas.length);
        for(uint i = 0; i < datas.length; i++) {
            hashedDatas[i] = keccak256(datas[i]);
        }

        bytes32 structHash = keccak256(abi.encode(
            EXECUTE_TYPEHASH,
            id,
            keccak256(abi.encodePacked(targets)),
            keccak256(abi.encodePacked(hashedDatas)),
            deadline
        ));
        digest = keccak256(abi.encodePacked("\x19\x01", DOMAIN_SEPARATOR, structHash));
    }

    function execute(uint256 id, address[] memory targets, bytes[] memory datas, uint256[] memory deadlines, bytes[] memory sigs) public payable onlyMultiSigOwner {
        require(_validSignature(id, targets, datas, deadlines, sigs), "invalid signatures");
        isExecuted[id] = true;
        for(uint256 i = 0; i < targets.length; i++) {
            targets[i].functionCall(datas[i]);
        }
        emit Executed(id, targets, datas);
    }

    function _validSignature(uint256 id, address[] memory targets, bytes[] memory datas, uint256[] memory deadlines, bytes[] memory sigs) private view returns (bool) {
        uint ownerLength = _owners.length();
        uint256 required = ownerLength / 2 + 1;
        require(!isExecuted[id], "tx is executed");
        require(sigs.length >= required, "sig num not enough");
        require(targets.length == datas.length, "INCONSISTENT_PARAMS_LENGTH");
        require(deadlines.length == sigs.length, "INCONSISTENT_PARAMS_LENGTH");

        address[] memory addrs = new address[](sigs.length);
        for(uint i = 0; i < sigs.length; i++) {
            require(deadlines[i] >= block.timestamp, "expired");
            bytes32 digest = hashTypeData(id, targets, datas, deadlines[i]);
            addrs[i] = digest.recover(sigs[i]);
        }
        require(_distinctOwners(addrs), "distinct owners");
        return true;
    }
  
    function _distinctOwners(address[] memory addrs) private view returns (bool) {
        if (addrs.length > _owners.length()) {
            return false;
        }
        for(uint i = 0; i < addrs.length; i++) {
            if (!_owners.contains(addrs[i])) {
                return false;
            }
            for(uint j = 0; j < i; j++) {
                if (addrs[i] == addrs[j]) {
                    return false;
                }
            }
        }
        return true;
    }

    function getOwners() external view returns (address[] memory owners) {
        uint256 length = _owners.length();
        owners = new address[](length);
        for(uint i = 0; i < length; i++) {
            owners[i] = _owners.at(i);
        }
    }

    function addOwner(address[] memory owners) external onlyOwner {
        _addOwner(owners);
    }

    function _addOwner(address[] memory owners) private {
        for(uint256 i = 0; i < owners.length; i++) {
            require(owners[i] != address(0), "Invalid owner address provided");
            _owners.add(owners[i]);
        }
    }

    function removeOwner(address[] memory owners) external onlyOwner {
        for(uint256 i = 0; i < owners.length; i++) {
            _owners.remove(owners[i]);
        }
        require(_owners.length() >= 1, "contract at least need one owner");
    }

    function sweepToken(IERC20 token, address receiver, uint256 amount) external onlyOwner {
        token.safeTransfer(receiver, amount);
    }

    function sweepETH(address receiver, uint256 amount) external onlyOwner {
        payable(receiver).transfer(amount);
    }

    receive() external payable {}
}
