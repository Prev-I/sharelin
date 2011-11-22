/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef Guid_HPP
#define Guid_HPP

class Guid
{
public:
	typedef char* iterator;
	typedef const char* const_iterator;
	Guid() { clear(); }
	Guid(const Guid& g) { copyFrom(g); }
	Guid(const char*);
	Guid& operator= (const Guid&);
	void generate();
	void copyFrom(const Guid& g);
	bool empty() const;
	void clear();
	const char* get() const { return bytes_; }
	char* bytes() { return bytes_; }
	static unsigned int size() { return 16; }
	iterator begin() { return bytes_; }
	iterator end() { return bytes_ + 16; };
	const_iterator begin() const { return bytes_; }
	const_iterator end() const { return bytes_ + 16; };

	template <typename T> 
	void assign(T from) {
		for(int i = 0; i < 16; ++i) 
			bytes_[i] = *from++;
	}

private:
	char bytes_[16];
};

bool operator< (const Guid&, const Guid&);
bool operator== (const Guid&, const Guid&);
bool operator!= (const Guid&, const Guid&);

#endif //Guid_HPP
