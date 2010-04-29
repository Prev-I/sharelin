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

#ifndef DOWNLOAD_HPP
#define DOWNLOAD_HPP

#include "sharedfileinfo.hpp"
#include "types.hpp"

class Application;

class Download
{
public:
	enum StatusType {TRANSFER, HASH, MOVE, DONE, PAUSED, QUEUED, STOPPED, ERROR, CANCELED};
	Download(Application& app, SFInfoPtr pInfo);

	//ID GetID() const { return id_; }
	StatusType Status() const { return status_; }
	byte Priority() const { return priority_; }
private:
	Application& app_;
	//ID id_;
	StatusType status_;
	byte priority_;
	SFInfoPtr pFileInfo_;
};


#endif //DOWNLOAD_HPP

