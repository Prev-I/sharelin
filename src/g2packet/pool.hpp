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

#ifndef POOL_HPP
#define POOL_HPP

class Pool
{
public:
	Pool(uint total, uint segmSize): total_(total), segmSize_(segmSize)
	{
		size_ = total_ * segmSize_ + total;
		pool_ = new char[size_];
		for(uint i = 0; i < size_; ++i) 
			pool_[i] = 0;
	}

	char* Attach(char*& p, uint& sz)
	{
		for(uint i = 0; i < total_; ++i)
			if(*Get(i) == 0)
			{
				*Get(i) = 1;
				p = Get(i) + 1;
				break;
			}

		sz = segmSize_;

		return p;
	}

	void Detach(char* p)
	{
		for(uint i = 0; i < total_ && p; ++i)
			if(Get(i) + 1 == p) *Get(i) = 0;
	}

	~Pool()
	{
		delete[] pool_;
	}

private:
	inline char* Get(uint n) { return pool_ + n * segmSize_ + n; }
	uint total_;
	uint segmSize_;
	uint size_;

	char* pool_;

};


#endif //POOL_HPP

