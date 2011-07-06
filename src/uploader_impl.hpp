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

#ifndef UPLOADER_IMP_HPP
#define UPLOADER_IMP_HPP

#include <vector>
#include <boost/scoped_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>

#include "io.hpp"
#include "types.hpp"
#include "filerange.hpp"
#include "filemap.hpp"
#include "sharedfile.hpp"
#include "uploader.hpp"
#include "trafmeter.hpp"
#include "g2queueinfo.hpp"
#include "g2httprequest.hpp"

class Gatekeeper;
class UploadBuffer;

class UploaderImp: public Uploader, public boost::enable_shared_from_this<UploaderImp>
{
public:
	UploaderImp(const Gatekeeper*);
	~UploaderImp();

	void OnTimer( std::time_t );
	void Enqueue(const G2::QueueInfo& q) { qinfo_ = q; }
	void Close();
	void Start();

	std::string Nick() const 	{ return request_.nick; }
	std::string Client() const 	{ return request_.client; }
	Ip::Endpoint Address() const 	{ return endpoint_; }
	StatusType Status() const 	{ return status_; }
	uint AvrRate() const 		{ return trafmet_.Rate(); }
	uint64 Sent() const 		{ return trafmet_.Transferred(); }
	std::string Path() const 	{ return path_; }
	Share::ManagedInfo GetFileInfo() const { return  fileInfo_; }

private:
	enum { RESERVED_BUFFER_SIZE = 256 * 1024 };

	class Unhandled: public std::runtime_error
	{
	public:
		Unhandled(int status, const std::string& msg): std::runtime_error(msg), status_(status) { }
		int Status() const { return status_; }
	private:
		int status_;
	}; 

	void DetachMe();
	void OnRequest( const bs::error_code& );
	void HandleRequest();
	void ProcessRequest();
	void TranslateRequest();
	void OnResponseSent( const bs::error_code& );
	void ComposeCommonHeaders( std::ostream& );
	void Transfer();
	void OnTransfer( const bs::error_code& );
	void StartSession(std::ostream&);

	TcpSocketPtr pSock_;
	Ip::Endpoint endpoint_;
	std::time_t timestamp_;
	boost::shared_ptr< FileMap > pMap_;
	bool bwlimit_;
	ba::streambuf requestBuf_;
	ba::streambuf responseBuf_;
	std::vector< char > outData_;
	StatusType status_;
	Share::ManagedInfo fileInfo_;
	std::time_t transferStarted_;
	G2::QueueInfo qinfo_;
	std::string path_;
	boost::scoped_ptr<UploadBuffer> pBuffer_;
	TrafMeter<uint64> trafmet_;
	G2::HttpRequest request_;
};

#endif //UPLOADER_IMP_HPP

