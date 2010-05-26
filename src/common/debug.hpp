#ifndef DEBUG_HPP
#define DEBUG_HPP

#include <iostream>
#include <assert.h>

namespace Debug {

template <typename T> void PrintHex(T begin, T end)
{
	for(T i = begin; i != end; ++i)
	{
		std::cout << std::uppercase << std::hex << (int(*i) & 0xFF);
		std::cout << ' ';
	}
	std::cout << std::dec;
	std::cout << std::endl;
}

} //namespace Debug

#endif //DEBUG_HPP

