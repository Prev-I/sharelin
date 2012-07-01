/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#ifndef FIO_FRAGMENT_HPP
#define FIO_FRAGMENT_HPP

#include <functional>

#include "integrity.hpp"
#include <byterange.hpp>
#include <iostream>
#include <assert.h>

namespace fio {

class Fragment: public ByteRange
{
public:
	Fragment(): ByteRange(), status_(integrity::EMPTY) {}

	virtual ~Fragment() {}

	Fragment(const ByteRange& r, integrity_t s): 
		ByteRange(r), status_(s) {}

	Fragment(file_offset_t offset, file_offset_t length, integrity_t s): 
		ByteRange(offset, length), status_(s) {}

	Fragment(const Fragment& f): ByteRange(f.offset(), f.length()), status_(f.status_) {} 
	/*
	{
		std::cout << std::endl;
		std::cout << "Copying fragment: " << f.offset() << ":" << f.length() << std::endl;
		std::cout << "Addr: " << &f << " " << this << std::endl;
		offset(f.offset());
		length(f.length());
		status_ = f.status_;
		std::cout << "Got: " << offset() << ":" << length() << std::endl;
		assert(offset() == f.offset() && length() == f.length());
	}

	Fragment& operator=(const Fragment& f)
	{
		if(&f != this)
		{
			std::cout << "COPY" << std::endl;
			offset(f.offset());
			length(f.length());
			status_ = f.status_;
		}
		return *this;
	}
	*/

	inline integrity_t status() const { return status_; };
	void status(integrity_t s) { status_ = s; }

private:
	integrity_t status_;
};

struct ColorComparer: public std::binary_function<const Fragment&, const Fragment&, bool>
{
	bool operator()(const Fragment& f1, const Fragment& f2) const 
	{
		return f1.status() == f2.status();
	}
};

} // namespace fio

#endif // FIO_FRAGMENT_HPP

