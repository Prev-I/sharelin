/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef VERBOSE_HPP
#define VERBOSE_HPP
#include <sstream>
#include <fstream>
#include <string>
#include <list>

std::string Timestamp();
	
class Verbose;

struct VerboseFlush{};

struct VerbTag
{
	VerbTag(const std::string& tag_): tag(tag_) {}
	template <typename OutStream>
	OutStream& operator<<(OutStream& ostr)
	{
		ostr << ' ' << tag << ' ';
		return ostr;
	}
	std::string tag;
};

class VerboseLevel {
	std::string buffer;
	Verbose* p_verbose;
	int level;
	std::string prefix;

public:
	VerboseLevel(Verbose* p, int n, const std::string& s = ""): p_verbose(p), level(n), prefix(s) {}
	template <typename T> VerboseLevel& operator<<(const T& data)
	{
		std::stringstream s;
		s << data;
		buffer += s.str(); 

		return *this;
	}
	VerboseLevel& operator<<(const VerboseFlush& f);
};

class Verbose {
friend class VerboseLevel;

public:
	typedef std::list <std::pair <int, std::string> > History;
	
private:
	History history;
	
	void OnData(const std::string& data, int lev);
	
	std::ofstream fout;
	int level;
	
public:
	History GetHistory();
	VerboseFlush flush;
	Verbose(): level(1), bas(this, 1), adv(this, 2), dev(this, 3), all(this, 4), fix(this, 1, "FIXME: ") {}
	Verbose(const std::string& fname);
	void SetLevel(int n) { level = n; }
	bool Open(const std::string& fname); 
	void Close() { fout.close(); }
	VerboseLevel bas;
	VerboseLevel adv;
	VerboseLevel dev;
	VerboseLevel all;
	VerboseLevel fix;
};



#endif //VERBOSE_HPP

extern Verbose verb;
