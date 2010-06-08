/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov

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

#ifndef G2_PACKET_HPP
#define G2_PACKET_HPP

#include <stack>
#include "packettype.hpp"
#include <stdexcept>
#include "header.hpp"
#include <assert.h>
#include "pool.hpp"
#include <cstring>
#include <stdexcept>
#include <vector>
#include "bytevector.hpp"
#include <iostream>
#include "bytepool.hpp"

namespace g2 {

class Packet
{
public:
	typedef ByteVector Buffer;
	Packet()
	{ 
		pBuffer_ = pool_.Get(); 
	}
	Packet(const Packet& pk)
	{
		pBuffer_ = pool_.Get();
		pBuffer_->assign(pk.pBuffer_->data(), pk.pBuffer_->size());
	}
	Packet& operator=(const Packet& pk)
	{
		if(&pk != this)
			pBuffer_->assign(pk.pBuffer_->data(), pk.pBuffer_->size());
		return *this;
	}
	~Packet() { pool_.Release(pBuffer_); }

	const char* Bytes() const { return pBuffer_->data(); }
	uint Size() const { return pBuffer_->size(); }
	Buffer* GetBuffer() { return pBuffer_; }

private:
	Buffer* pBuffer_;
	static BytePool pool_;
};

} //namespace g2

#endif //G2_PACKET_HPP
