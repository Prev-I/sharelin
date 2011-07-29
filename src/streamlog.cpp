#include "streamlog.hpp"
StreamLog& operator<<(StreamLog& s, std::ostream& (*f)(std::ostream&))
{
	Logger::Instance()->Log(s.level(), s.message());
	s.reset();
	return s;
}
