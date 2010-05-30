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

#include <boost/enable_shared_from_this.hpp>
#include "types.hpp"
#include "ip.hpp"
#include "io.hpp"
#include "sharedfile.hpp"
#include <vector>
#include <ostream>
#include "structures.hpp"
#include <string>
#include "dlbuffer.hpp"

class Download;
class TrafManager;
class Application;

class Downloader: public boost::enable_shared_from_this<Downloader>
{
	enum StatusType {IDLE, CONNECT, FETCH_TIGER, FETCH_FILE};
public:
	enum DetachReason {ERROR, NOPARTS, TIMEOUT};
	Downloader(Application&, Download& dl, SourceHostEx::Ptr pHost, const std::string&);	
	~Downloader();
	void OnTimer();
	void FetchFile();
	void FetchTiger();
	bool HasTiger();
	void SetMyNick(const std::string& s) { mynick_ = s; }
	void OnFileReply(const bs::error_code&);
	StatusType Status() const { return status_; }
	uint AvrRate() const { return avrRate_; }

	static uint Count() { return instanceCount_; }
	
private:
	typedef std::vector<char> BytesContainer;
	typedef std::vector<FileRange> RangesContainer;
	enum {CONNECT_EXPIRED = 10};
	enum {BUFFER_SIZE = 100 * 1024};

	void OnConnected(const bs::error_code&);
	void OnHeadersSent(const bs::error_code&);
	void OnHeadersReceived(const bs::error_code&);
	bool HandleResponse();
	void ComposeCommonHeaders(std::ostream&);
	void DoRequest();
	void DetachMe();

	Application& app_;
	ba::ip::tcp::socket socket_;
	Download& download_;
	SourceHostEx::Ptr pHost_;
	ba::streambuf response_;
	ba::streambuf request_;
	SharedFile file_;
	BytesContainer buffer_;
	std::time_t timestamp_;
	StatusType status_;
	RangesContainer ranges_;
	DLBuffer::Ptr pFile_;
	std::string tigerUri_;
	uint avrRate_;
	std::string mynick_;
	std::string uri_;
	
	static uint instanceCount_;
};

#endif //DOWNLOADER_HPP

