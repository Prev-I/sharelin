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

#ifndef VERBOSE_H
#define VERBOSE_H
#include <string>
#include "thread.h"
#include <fstream>
#include <vector>

class Verbose;

class Verbose {
	int level;
	Mutex mx;
	Mutex mx_log;
	std::fstream log;
	void AppendLog(std::string s);
//	std::queue<std::string> history;

public:
	enum Level {NONE=0, BASIC=1, ADV=2, DEV=3, ALL=4};
	
	void SetLevel(int n);
	void Print(std::string s, int n = 1);
	void PrintDev(const std::string& s);
	void PrintAdv(const std::string& s);
	void Fixme(std::string s, std::string f = "");
//	void GetHistory(std::vector& vec);
	Verbose(int lev = 1);
};

std::string GetTimestamp();

#endif //VERBOSE_H
