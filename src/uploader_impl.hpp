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
#include "io.hpp"
#include "types.hpp"
#include "filerange.hpp"
#include "filemap.hpp"
#include "sharedfile.hpp"
#include "uploader.hpp"
#include <boost/enable_shared_from_this.hpp>
#include "trafmeter.hpp"
#include "g2queueinfo.hpp"
#include <boost/scoped_ptr.hpp>

class Gatekeeper;
class UploadBuffer;

class UploaderImp: public Uploader, public boost::enable_shared_from_this<UploaderImp>
{
public:
	UploaderImp(const Gatekeeper*);
	~UploaderImp();
	Ip::Endpoint Address() const { return endpoint_; }
	void OnTimer( std::time_t );
	void Enqueue(const G2::QueueInfo& q) { qinfo_ = q; }
	void Close();
	std::string Nick() const { return nick_; }
	Share::ManagedInfo GetFileInfo() const { return  fileInfo_; }
	uint64 Sent() const { return trafmet_.Transferred(); }
	std::string Path() const { return path_; }
	uint AvrRate() const;
	StatusType Status() const { return status_; }
	void Start();
	std::string ClientName() const { return client_; }

private:
	enum MethodType { GET, HEAD };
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
	bool keepAlive_;
	ba::streambuf request_;
	ba::streambuf response_;
	std::vector< char > outData_;
	MethodType method_;
	StatusType status_;
	std::string urn_;
	Share::ManagedInfo fileInfo_;
	std::string nick_;
	std::time_t transferStarted_;
	G2::QueueInfo qinfo_;
	std::string path_;
	std::string client_;
	boost::scoped_ptr<UploadBuffer> pBuffer_;
	TrafMeter<uint64> trafmet_;
	FileRange range_;
};

#endif //UPLOADER_IMP_HPP

