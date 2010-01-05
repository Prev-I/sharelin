#ifndef DEBUG_HPP
#define DEBUG_HPP

//debugging macros from Mutella
#ifdef DEBUG

#include <iostream>
#include <assert.h>
#define ASSERT(cond) assert(cond)
#define VERIFY(cond) assert(cond)
#define TRACE1(message) std::cout << message << std::endl << std::flush
#define TRACE2(message1, message2) std::cout << message1 << message2 << std::endl << std::flush
#define TRACE3(message1, message2, message3) std::cout << message1 << message2 << message3 << std::endl << std::flush
#define TRACE4(message1, message2, message3, message4) std::cout << message1 << message2 << message3 << message4 << std::endl << std::flush
#define TRACE(message) TRACE1(message)

#else

#define ASSERT(cond)
#define VERIFY(cond) cond
#define TRACE1(message)
#define TRACE2(message1, message2)
#define TRACE3(message1, message2, message3)
#define TRACE4(message1, message2, message3, message4)
#define TRACE(message)

#endif //DEBUG

#endif //DEBUG_HPP

