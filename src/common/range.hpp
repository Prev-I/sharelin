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

#ifndef RANGE_HPP
#define RANGE_HPP

#include <stdexcept>

template <class T> class Range
{
public:
	Range(): offset_(T()), length_(T()) {}
	Range(T off, T len): offset_(off), length_(len) {} 
	void Reset() { Set(T(), T()); }
	bool Empty() const { return length_ == T(); }
	void Set(T off, T len)
	{
		offset_ = off;
		length_ = len;
	}
	void SetBoundary(T first, T last)
	{
		offset_ = first;
		length_ = last - first + 1;
	}

	bool Intersects(const Range<T>& r) const
	{
		return !( Offset() + Length() <= r.Offset() || Offset() >= r.Offset() + r.Length());
	}
	
	bool Includes(const Range<T>& r) const
	{
		return First() <= r.First() && Last() >= r.Last();
	}


	T Offset() const { return offset_; }
	T Length() const { return length_; }
	T First() const { return offset_; }
	T Last() const { return offset_ + length_ - 1; }
	void Offset(T val) { offset_ = val; }
	void Length(T val) { length_ = val; }
	void First(T val) { offset_ = val; }
	void Last(T val) 
	{ 
		if(val < offset_) throw std::range_error ("last < first");
		length_ = val - offset_ + 1; 
	}

private:
	T offset_;
	T length_;
};

template <typename T>
bool operator< (const Range<T>& r1, const Range<T>& r2)
{
	return r1.Offset() < r2.Offset();
}

template <typename T>
bool operator== (const Range<T>& r1, const Range<T>& r2)
{
	return r1.Offset() == r2.Offset() && r1.Length() == r2.Length();
}

template <typename T>
bool operator!= (const Range<T>& r1, const Range<T>& r2)
{
	return !(r1.Offset() == r2.Offset());
}

#endif //RANGE_HPP

