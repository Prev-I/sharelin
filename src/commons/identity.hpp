#ifndef IDENTITY_HPP
#define IDENTITY_HPP
#include <string>
#include "types.hpp"

const std::string MY_NAME = "Sharelin";
const std::string MY_VERSION = "0.1.8-dev";
const uint MY_BIRTHDAY = 20090823;
const std::string MY_FULL_NAME = MY_NAME + "-" + MY_VERSION;
const std::string MY_VENDOR_STRING = "SHLN";
const uint32 MY_VENDOR_ID = uint32('S') << 24 | uint32('H') << 16 | uint32('L') << 8 | uint32('N');

#endif //IDENTITY_HPP
