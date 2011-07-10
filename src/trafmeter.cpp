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

#include "trafmeter.hpp"
#include <stdexcept>

void TrafMeter::Update(std::time_t now)
{
	if(timestamp_ == 0) timestamp_ = now;

	if(now < timestamp_) throw std::runtime_error("TrafMeter::Update: now < timestamp");

	const std::time_t delay = now - timestamp_;

	if(delay == 0) return;

	for(unsigned int i = 0; i < HISTORY_SIZE; ++i)
	{
		if(int(i) >= delay) history_[i - delay] = history_[i];
		history_[i] = 0;
	}	

	if(delay < HISTORY_SIZE)
		history_[HISTORY_SIZE - delay] = current_;
	current_ = 0;

	rate_ = 0;
	for(unsigned int i = 0; i < HISTORY_SIZE; ++i)
		rate_ += history_[i] / HISTORY_SIZE;
}

void TrafMeter::Reset()
{
	timestamp_ = 0;
	totalGBytes_ = 0;
	totalBytes_ = 0;
	current_ = 0;
	for(unsigned int i = 0; i < HISTORY_SIZE; ++i) history_[i] = 0;
}

void TrafMeter::Add(unsigned int n)
{
	current_ += n;

	const unsigned int GB = 1024 * 1024 * 1024;

	if(n >= GB)
	{
		totalGBytes_ += n / GB;
		n %= GB;
	}

	if(n + totalBytes_ >= GB)
	{
		totalGBytes_ += (n + totalBytes_) / GB;
		totalBytes_ = (n + totalBytes_) % GB;
	}
	else totalBytes_ += n;
}

