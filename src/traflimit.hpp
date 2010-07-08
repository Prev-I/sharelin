/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C)  2008-2010 Andrey Stroganov <savthe@gmail.com>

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

#ifndef TRAFLIMIT_HPP
#define TRAFLIMIT_HPP

class TrafLimit
{
public:
	typedef unsigned int uint;
	TrafLimit(uint max = 0): max_(max), used_(0), timestamp_(0), usage_(0) {}
	void Max(uint max) { max_ = max; }
	uint Max() const { return max_; }
	uint Amount() const { return max_ - used_; }

	void OnTimer(uint now)
	{
		if(now != timestamp_)
		{
			timestamp_ = now;
			usage_ = (usage_ + used_) / 2;
			used_ = 0;
		}
	}

	uint Use(uint use)
	{
		use = use < Amount() ? use : Amount();
		used_ += use;
		return use;
	}

	unsigned Usage()
	{
		return usage_;
	}

protected:
	uint max_;
	uint used_;
	uint timestamp_;
	uint usage_;
};

#endif //TRAFLIMIT_HPP

