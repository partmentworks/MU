CMAKE_MINIMUM_REQUIRED(VERSION 3.10)
PROJECT(CHAINGAME)

AUX_SOURCE_DIRECTORY(./ SRC_LIST)
SET(EXECUTABLE_OUTPUT_PATH ./)

ADD_DEFINITIONS(-g -W -Wall -Wno-unused-parameter -Wno-class-memaccess -Wno-deprecated -DLINUX -D_REENTRANT -D_FILE_OFFSET_BITS=64 -DAC_HAS_INFO -DAC_HAS_WARNING -DAC_HAS_ERROR -DAC_HAS_CRITICAL -DTIXML_USE_STL -DHAVE_CXX_STDHEADERS ${CMAKE_CXX_FLAGS})

INCLUDE_DIRECTORIES(
./
~/commonlib/include/json
~/commonlib/include/svrutil2
~/commonlib/include/mysql
~/commonlib/include/dbapi
~/commonlib/include/abi
)
LINK_DIRECTORIES(
./
~/commonlib/lib
/usr/local/lib
)

ADD_EXECUTABLE(chaingame ${SRC_LIST})

TARGET_LINK_LIBRARIES(chaingame pthread dl z curl crypto ssl mysqlclient json netutil svrutil dbapi web3c secp256k1)
