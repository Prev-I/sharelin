/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef CONVCOMMON_HPP
#define CONVCOMMON_HPP

#include <stdexcept>
#include <iostream>

namespace Conv {

typedef unsigned char byte;

class Error: public std::runtime_error
{
public:
	Error(const std::string& err): std::runtime_error(err) {}
};

const std::size_t ANY_SIZE = -1;

template <class OutputIterator>
class Wrapper
{
public:
	Wrapper(OutputIterator& i, std::size_t maxSize = ANY_SIZE):
		i_(&i), maxSize_(maxSize), outputSize_(0) {}

	void Put(char c)
	{
		if(outputSize_ >= maxSize_)
			throw Error("Size limit");
		**i_ = c;
		Next();
		++outputSize_;
	}

	void Next() { ++(*i_); }


	std::size_t OutputSize() const { return outputSize_; }

private:
	OutputIterator* i_;
	std::size_t maxSize_;
	std::size_t outputSize_;
};

template <class OutputIterator>
class ConverterIterator
{
public:
	ConverterIterator(Wrapper<OutputIterator>& w): 
		w_(&w) {}
	ConverterIterator<OutputIterator>& operator=(char c)
	{
		w_->Put(c);
		return *this;
	}

	std::size_t OutputSize() const { return w_->OutputSize(); }
	ConverterIterator<OutputIterator>& operator++() { return *this; }
	ConverterIterator<OutputIterator>& operator*() { return *this; }
	ConverterIterator<OutputIterator> operator++(int) { return *this; }

private:
	Wrapper<OutputIterator>* w_;
};

} //namespace Conv

#endif //CONVCOMMON_HPP
