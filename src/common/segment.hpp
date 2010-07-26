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

#ifndef SEGMENT_HPP
#define SEGMENT_HPP

#include <stdexcept>

template <class T> class Segment
{
public:
	Segment()
	{
		Clear();
	}

	Segment(const T& first, const T& last)
	{
		Set(first, last);
	}

	void Set(const T& first, const T& last)
	{
		if(last < first && last != Previous(first)) 
			throw std::range_error("last < first - 1");
		first_ = first;
		last_ = last;
	}

	void Clear()
	{
		Set(T(), Previous(T()));
	}

	bool Empty() const 
	{
		return last_ < first_;
	}

	bool Intersects(const Segment<T>& s) const
	{
		return !Empty() && !s.Empty() && !(last_ < s.First() || first_ > s.Last());
	}

	bool Contains(const Segment<T>& s) const
	{
		return (first_ < s.First() || first_ == s.First()) && (s.Last() < last_ || s.Last() == last_);
	}

	bool Contains(const T& val) const
	{
		return (first_ < val || first_ == val) && (val < last_ || val == last_);
	}

	T First() const { return first_; }
	T Last() const { return last_; }
	void First(const T& val) { Set(val, last_); }
	void Last(const T& val) { Set(first_, val); }

private:
	inline T Previous(T val)
	{
		return --val;
	}

	T first_;
	T last_;
};

template <typename T>
bool operator< (const Segment<T>& r1, const Segment<T>& r2)
{
	return r1.First() < r2.First();
}

template <typename T>
bool operator== (const Segment<T>& r1, const Segment<T>& r2)
{
	return r1.First() == r2.First() && r1.Last() == r2.Last();
}

template <typename T>
bool operator!= (const Segment<T>& r1, const Segment<T>& r2)
{
	return !(r1 == r2);
}

#endif //SEGMENT_HPP

