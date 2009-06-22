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

#ifndef BUFFER_H
#define BUFFER_H
#include <string>
#include "types.h"
#include <vector>
struct bad_length{};

class Buffer {
	std::vector<byte> data;

public:
	Buffer(const Buffer& buf);
	Buffer();
	Buffer& operator= (const Buffer& buf);
	
	void Put(const byte* src, uint len);
	void Put(const std::string& str);
	void Clear();
	uint Size() const;
	void Pop(byte* dst, uint len);
	void PopString(std::string& s);
	void Pop(uint len);
	const byte* Get() const;
	bool IsEmpty() const;
	const byte* Get(uint pos) const;
	bool Uncompress();

};
#endif //BUFFER_H
