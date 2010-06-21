/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef UPLOADER_HPP
#define UPLOADER_HPP

#include "io.hpp"
#include "ip.hpp"
#include <boost/enable_shared_from_this.hpp>
#include <boost/shared_ptr.hpp>
#include <ctime>
#include "types.hpp"
#include "filerange.hpp"
#include "filemap.hpp"
#include "sharedfile.hpp"
#include <vector>

class Application;

class Uploader: public boost::enable_shared_from_this< Uploader >
{
public:
	typedef boost::shared_ptr< Uploader > Ptr;

	Uploader(Application&, TcpSocketPtr, ip::Endpoint);
	ip::Endpoint GetEndpoint() const { return endpoint_; }
	void OnTimer( std::time_t );
	void SetQueuePos( uint pos ) { queue_ = pos; }
	void Close();

private:
	enum ErrorType { 
		BAD_REQUEST = 400,
		NOT_FOUND = 404
	};

	class Error: public std::runtime_error
	{
		public:
			Error( ErrorType err, const std::string& msg ):
				err_( err ), std::runtime_error( msg ) { }
			ErrorType GetError() const { return err_; }

		private: 
			ErrorType err_;
	}; 

	void DetachMe();
	void OnRequest( const bs::error_code& );
	void HandleRequest();

	Application& app_;
	TcpSocketPtr pSock_;
	ip::Endpoint endpoint_;
	uint queue_;
	std::time_t timestamp_;
	FileRange range_;
	SharedFile file_;
	boost::shared_ptr< FileMap > pMap_;
	file_offset_t totalSent_;
	file_offset_t offset_;
	bool bwlimit_;
	bool keepAlive_;
	ba::streambuf request_;
	ba::streambuf response_;
	std::vector< char > buffer_;
};

#endif //UPLOADER_HPP

