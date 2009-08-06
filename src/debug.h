#ifndef DEBUG_H
#define DEBUG_H

//debugging macros from Mutella
#ifdef DEBUG

#include <assert.h>
#define ASSERT(cond) assert(cond)
#define VERIFY(cond) assert(cond)
#define TRACE1(message) cout << message << endl << flush
#define TRACE2(message1, message2) cout << message1 << message2 << endl << flush
#define TRACE3(message1, message2, message3) cout << message1 << message2 << message3 << endl << flush
#define TRACE4(message1, message2, message3, message4) cout << message1 << message2 << message3 << message4 << endl << flush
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

#endif //DEBUG_H

