/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#ifndef TRAFMETER_HPP
#define TRAFMETER_HPP

#include <ctime>
#include <stdexcept>
#include <assert.h>

template<typename NumericType>
class TrafMeter
{
public:
	TrafMeter() { reset(); }

	void reset()
	{
		timestamp_ = 0;
		transferred_ = 0;
		current_ = 0;
		rate_ = 0;

		v_[0] = 0;
		v_[1] = 0;
		v_[2] = 0;
	}

	void add(NumericType n)
	{
		current_ += n;
		transferred_ += n;
	}

	NumericType total() const { return transferred_; }
	NumericType rate() const { return rate_; }

	void update()
	{
		const std::time_t now = std::time(0);

		if(timestamp_ == 0) timestamp_ = now;

		if(now < timestamp_) throw std::runtime_error("TrafMeter::Update: now < timestamp");

		const std::time_t delay = now - timestamp_;
		assert(delay >= 0);

		switch(delay)
		{
			case 0: return;
			case 1: v_[0] = v_[1]; v_[1] = v_[2]; v_[2] = current_;
			case 2: v_[0] = v_[2]; v_[1] = v_[2] = current_ / 2;
			case 3: v_[0] = v_[1] = v_[2] = current_ / 3;
			default: v_[0] = v_[1] = v_[2] = 0;
		}

		current_ = 0;
		rate_ = (v_[0] + v_[1] + v_[2]) / 3;

		timestamp_ = now;
	}

private:
	NumericType v_[3];
	NumericType current_;
	std::time_t timestamp_;
	NumericType transferred_;
	NumericType rate_;
};

#endif //TRAFMETER_HPP

