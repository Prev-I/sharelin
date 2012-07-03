/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#ifndef DOWNLOADER_HPP
#define DOWNLOADER_HPP

#include <ctime>
#include <vector>
#include <string>

#include <boost/enable_shared_from_this.hpp>

#include "types.hpp"
#include "filemapptr.hpp"
#include "byterange.hpp"
#include "sourcehost.hpp"
#include "file.hpp"

class Download;

class Downloader
{
public:
	enum TaskType {NONE, FETCH_TIGER, FETCH_FILE};
	enum StatusType {IDLE, ERROR, CONNECT, TRANSFER, CHAT, QUEUE, CLOSED};

	typedef std::vector<ByteRange> Ranges;
	typedef boost::shared_ptr<Downloader> Ptr;

	virtual ~Downloader() = 0;
	virtual void Connect() = 0;
	virtual void Close() = 0;
	virtual void OnTimer( std::time_t ) = 0;
	virtual void FetchTiger() = 0;
	virtual void fetch_file(std::string, File, ByteRange) = 0;

	virtual uint AvrRate() const = 0;
	virtual bool Pushed() const = 0;
	virtual TaskType task() const = 0;
	virtual uint QueuePos() const = 0;
	virtual StatusType status() const = 0;
	virtual ByteRange range() const = 0;
       	virtual uint QueueTotal() const = 0;	
	virtual bool HasTiger() const = 0;
	virtual uint64 Transferred() const = 0;
	virtual SourceHostEx::Ptr HostInfo() const = 0;
	virtual uint CompletedTasks() const = 0;
	virtual Ranges ranges() const  = 0;
};

#endif //DOWNLOADER_HPP

