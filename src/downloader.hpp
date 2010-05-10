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

class Application;
class Download;

class Downloader: public boost::enable_shared_from_this<Downloader>
{
	enum StatusType {CONNECT, FETCH_TIGER, FETCH_FILE};
public:
	Downloader(Application& app, Download& dl, const std::string& uri, IP::Endpoint endpoint, SharedFile file);	
	void OnTimer();
	void FetchFile();
	void FetchTiger();
	bool HasTiger();
	void OnFileReply(const bs::error_code&);
	StatusType Status() const { return status_; }
	
private:
	typedef std::vector<char> BytesContainer;
	typedef std::vector<Range> RangesContainer;
	enum {CONNECT_EXPIRED = 10};

	void OnConnected(const bs::error_code& err);
	void ComposeCommonHeaders(std::ostream&);
	void DetachMe();

	Application& app_;
	Download& download_;
	std::string fileUri_;
	ba::ip::tcp::socket socket_;
	IP::Endpoint endpoint_;
	ba::streambuf response_;
	ba::streambuf request_;
	SharedFile file_;
	BytesContainer buffer_;
	std::time_t timestamp_;
	StatusType status_;
	RangesContainer ranges_;
	Range fileRange_;
	std::string tigerUri_;
};

#endif //DOWNLOADER_HPP

