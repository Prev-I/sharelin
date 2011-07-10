/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009-2011  Andrey Stroganov <savthe@gmail.com>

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

#include "downloader_impl.hpp"
#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include "identity.hpp"
#include <assert.h>
#include "download.hpp"
#include "system.hpp"
#include "settings.hpp"
#include "filemap.hpp"
#include "tigertree.hpp"
#include "trafmanager.hpp"
#include "type2stream.hpp"

using boost::lexical_cast;
using boost::bad_lexical_cast;
using boost::istarts_with;
using boost::trim;

uint DownloaderImpl::instanceCount_ = 0;

namespace {

template <typename T>
void ExtractAvailableRanges(std::string value, T out)
{
	if(!boost::istarts_with(value, "bytes")) return;
	value.erase(0, 7);
	boost::replace_all(value, ",", " ");
	boost::replace_all(value, "-", " ");

	std::stringstream s(value);
	file_offset_t first, last;
	while((s >> first >> last) && first <= last)
	{
		FileRange r;
		r.SetBoundary(first, last);
		*out++ = r;
	}
}

void ExtractAltLocation(const std::string& value, Download& download)
{	
	std::stringstream s(value);
	std::string line;
	while(std::getline(s, line, ','))
	{
		trim(line);
		const std::string uri = line.substr(0, line.find(' '));
		SourceHost host;
		if(host.FromUri(uri))
		       	download.AddSource(host);
	}
}

}


DownloaderImpl::DownloaderImpl(Download& dl, const Ip::Endpoint& ep):
	pSocket_(new ba::ip::tcp::socket(System::GetIo())),
	download_(dl),
	streamBuf_(STREAMBUF_SIZE),
	pushed_(false),
	status_(CONNECT),
	tasksCount_(0),
	endpoint_(ep)
{
	++instanceCount_;

	timestamp_ = System::Now();
}

DownloaderImpl::DownloaderImpl(Download& dl, TcpSocketPtr pSocket, const Ip::Endpoint& ep):
	pSocket_(pSocket),
	download_(dl),
	response_(STREAMBUF_SIZE),
	pushed_(true),
	status_(CONNECT),
	tasksCount_(0),
	endpoint_(ep)
{
	++instanceCount_;

	timestamp_ = System::Now();
}

DownloaderImpl::~DownloaderImpl()
{
	assert(status_ == CLOSED);
	--instanceCount_;
}

void DownloaderImpl::Connect()
{
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(endpoint_.address.Reversed()), endpoint_.port);
	pSocket_->async_connect(asioEndpoint, boost::bind(&DownloaderImpl::OnConnected, shared_from_this(), ba::placeholders::error));
}

void DownloaderImpl::CancelTask()
{
	range_.Reset();
	if(status_ == TRANSFER) status_ = IDLE;
	
	/*
	if(task_ == FETCH_FILE && pFileMap_ && !range_.Empty())
	{
		pFileMap_->SetEmpty(range_);
		range_.Reset();
	}
	*/
}

/*
void DownloaderImpl::Push()
{
	const GUID guid = pHost_->guid;
	if(!guid.Empty() && !pHost_->hubs.empty())
		download_.Push(guid, pHost_->hubs[rand() % pHost_->hubs.size()]);
}
*/

void DownloaderImpl::OnTimer( std::time_t now )
{
	trafmet_.Update( now );
	if( (status_ == CHAT || status_ == CONNECT || status_ == TRANSFER) && System::Since(timestamp_) > 10 ) 
	{
		if(status_ == CONNECT)
			System::LogAdv() << "Download connection timeout: " << endpoint_ << std::endl;
		else 
			System::LogAdv() << "Download connection stalled: " << endpoint_ << std::endl;
		DetachMe();
		return;
	}

	if( status_ == TRANSFER )
	{
		if(!active_) Transfer();
	}
	else if( status_ == QUEUE )
	{
		if(uint(System::Since(timestamp_)) > qinfo_.pollMin + 3)
		{
			status_ = IDLE;
			download_.OnIdle( shared_from_this() );
		}
	}
}

void DownloaderImpl::StreamToBuffer(std::istream& s)
{
	while(s.good())
	{
		const char c = s.get();
		if(s.good()) buffer_.push_back(s);
	}
}

void DownloaderImpl::OnConnected(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		timestamp_ = System::Now();
		status_ = IDLE;
		download_.OnIdle(shared_from_this());
	}
	else if(err != ba::error::operation_aborted)
	{
		status_ = ERROR;
		System::LogAdv() << "Error connecting to " << endpoint_ << " " << err.message() << std::endl;
		DetachMe();
	}
}

void DownloaderImpl::DetachMe()
{
	Close();
	boost::shared_ptr <DownloaderImpl> me(shared_from_this());
	download_.Detach(me);
}

void DownloaderImpl::Transfer()
{
	const file_offset_t want = range_.Length() - content_.size();
	const uint reserved = System::GetTraffIn()->Use(endpoint_, want);

	active_ = reserved;

	if(active_)
	{
		buffer_.resize(reserved);
		ba::async_read(*pSocket_, ba::buffer(buffer_), ba::transfer_all(), 
				boost::bind(&DownloaderImpl::OnTransfer, shared_from_this(), ba::placeholders::error));
	}
}

void DownloaderImpl::TaskComplete()
{
	++tasksCount_;
	if(task_ == FETCH_FILE) download_.OnFileRange(&content_[0], range_);
	else if(task_ == FETCH_TIGER) download_.OnTiger(&content_[0], range_.Length());
	else assert(!"we shouldn't be there");

	range_.Reset();
	status_ = IDLE;
	download_.OnIdle(shared_from_this());
}

void DownloaderImpl::OnData()
{
	timestamp_ = System::Now();
	trafmet_.Add(buffer_.size());
	content_.insert(content_.end(), buffer_.begin(), buffer_.end());

	//if(task_ == FETCH_TIGER) std::cout << offset_ << "/" << range_.Length() << std::endl;
	if(content_.size() == range_.Length()))
		TaskComplete();
	else 
	{
		assert(content_.size() < range_.Length());
		Transfer();
	}
}

/*
uint DownloaderImpl::AvrRate() const 
{
	if(status_ == TRANSFER)
	{
		std::time_t duration = System::Now() - transferStart_;
		return duration == 0 ? offset_ : offset_ / duration;
	}
	return 0;
}
*/


void DownloaderImpl::OnTransfer(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		//assert(socket_.is_open());
		active_ = false;
		OnData();
	}
	else if(err != ba::error::operation_aborted)
	{
		status_ = ERROR;
		System::LogAdv() << "Downloader::OnTransfer " << endpoint_ << " error => " << err.message() << std::endl;;
		DetachMe();
	}
}

void DownloaderImpl::Close()
{
	if(status_ == CLOSED) return;
	status_ = CLOSED;
	CancelTask();
	if(pSocket_->is_open()) pSocket_->close();
}

void DownloaderImpl::OnHeadersSent(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err) 
	{
		timestamp_ = System::Now();
		ba::async_read_until(*pSocket_, streamBuf_, "\r\n\r\n", 
				boost::bind(&DownloaderImpl::OnHeadersReceived, shared_from_this(), ba::placeholders::error));
	}
	else if(err != ba::error::operation_aborted)
	{
		status_ = ERROR;
		System::LogAdv() << "DownloaderImpl::OnHeadersSent " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

		
void DownloaderImpl::HandleResponse()
{
	std::istream s(&streamBuf_);
	int code;
	offset_ = 0;

	std::string header;
	if( !(s >> header >> code) )
		throw std::runtime_error("Can't parse reply code");
	getline(s, header);

	file_offset_t first = 0, last = 0, total = 0, contentLength = 0;

	while(std::getline(s, header) && header != "\r")
	{
		std::string value = boost::trim_copy(header.substr(header.find(':') + 1));

		if(istarts_with(header, "X-Available-Ranges:"))
		{
			ranges_.clear();
			ExtractAvailableRanges(value, std::back_inserter(ranges_));
		}
		else if(istarts_with(header, "Alt-Location:"))
		{
			ExtractAltLocation(value, download_);
		}
		else if(tigerUri_.empty() && istarts_with(header, "X-Thex-URI:"))
 		{
 			//urn:tree:tiger/:BASE32HASH
 			std::string::size_type i = value.find("urn:tree:tiger/:");
			if(i != std::string::npos)
			{
				tigerUri_ = "/gnutella/tigertree/v3?";
				while(i < value.size() && value[i] != '&' && value[i] != ';')
					tigerUri_.push_back(value[i++]);
			}
		}
		/*
		else if(istarts_with(header, "X-PerHost:"))
		{
			uint n = lexical_cast<uint>(value);
			if( n < 4 ) pHost_->maxConnections = n;
		}
		*/
		else if(istarts_with(header, "Retry-After:"))
		{
			//pHost_->connectAfter = System::Now() + lexical_cast<uint>(value);
			//handled in downloader
		}
		else if(istarts_with(header, "Content-Length:"))
			contentLength = lexical_cast<file_offset_t>(value);
		else if(istarts_with(header, "X-Queue:"))
		{
			if(code == 503)
			{
				CancelTask();
				status_ = QUEUE;
				qinfo_.FromString( value );
			}
		}
		else if(istarts_with(header, "Content-Range:"))
		{
			if(sscanf(value.c_str(), "bytes%*c%llu-%llu/%llu", &first, &last, &total) < 3 || first > last || total == 0)
				throw std::range_error("Host provided invalid range info");
		}
		else
		{
		}
	}

	switch (code)
	{
		case 200: case 206:
		{
			if(task_ == FETCH_FILE)
			{
				if(range_.First() != first || range_.Last() != last)
				{
					System::LogAdv() << "Host " << endpoint_ << " is forcing range " << first << "-" << last <<
						" instead of " << range_ << std::endl;
					throw std::range_error("Forced ranges are not allowed");
				}
				//std::cout << "Getting range " << range_.First() << "-" << range_.Last() << 
				//	" from " << pHost_->endpoint << std::endl;
			}
			else
			{
				assert(task_ == FETCH_TIGER);
				if(contentLength == 0) throw std::range_error("Length of tiger tree is 0");
				if(contentLength >= 24 * 1024) throw std::range_error("Tiger tree is too large");
				range_.Set(0, contentLength);
				System::LogAdv() << "Getting tiger tree from " << endpoint_ << std::endl;

			}
			status_ = TRANSFER;
			offset_ = 0;
			transferStart_ = System::Now();
			StreamToBuffer(s);
			OnData();

			break;
		}
		case 503:
 		{
			System::LogAdv() << "Host " << endpoint_ << " is busy to upload.";
			if(status_ == QUEUE) System::Log() << " Waiting in queue " << qinfo_.position << " of " << qinfo_.length;
			System::Log() << std::endl;
			if(status_ != QUEUE) throw std::runtime_error("Refused");
			break;
		}
		default: throw std::runtime_error("Refused");
	}
}

/*
void DownloaderImpl::UpdateQueue(const std::string& info)
{
	int pollMin = 0;
	int pollMax = 0;
	queue_.timestamp = System::Now();
	std::vector< std::string > v;
	boost::split(v, info, boost::is_any_of(","));
	for(uint i = 0; i < v.size(); ++i)
	{
		if(v[i].empty()) continue;
		std::sscanf(v[i].c_str(), "position=%d", &queue_.pos);
		std::sscanf(v[i].c_str(), "length=%d", &queue_.total);
		std::sscanf(v[i].c_str(), "pollMin=%d", &pollMin);
		std::sscanf(v[i].c_str(), "pollMax=%d", &pollMax);
		queue_.pollMin = pollMin;
		queue_.pollMax = pollMax;
	}
}
*/

void DownloaderImpl::OnHeadersReceived(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		timestamp_ = System::Now();
		try { HandleResponse(); }
		catch (std::exception& e)
		{
			System::LogAdv() << "Error in downloader " << endpoint_ << " => " << e.what() << std::endl; 
			status_ = ERROR;
			DetachMe();
		}
	}
	else if (err != ba::error::operation_aborted)
	{
		status_ = ERROR;
		System::LogDev() << "Downloader::OnHeadersReceived " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void DownloaderImpl::ComposeCommonHeaders(std::ostream& ostr)
{
	ostr << "Host: " << endpoint_.ToString() << "\r\n";
	ostr << "Connection: Keep-Alive" << "\r\n";
	ostr << "X-Features: g2/1.0" << "\r\n";
	ostr << "User-Agent: " << Ident::fullname << "\r\n";
	ostr << "Listen-IP: " << System::SelfEndpoint() << "\r\n";
	ostr << "X-Queue: 0.1" << "\r\n";
	ostr << "X-Nick: " << System::GetSettings()->general.userName << "\r\n";
}

void DownloaderImpl::FetchTiger()
{
	task_ = FETCH_TIGER;
	tigerBuffer_.clear();
	assert(HasTiger());
	timestamp_ = System::Now();
	System::LogAdv() << "Requesting tiger tree from " << endpoint_ << std::endl;
	std::ostream r(&streamBuf_);
	r << "GET " << tigerUri_ << " HTTP/1.1" << "\r\n";
	r << "Accept: application/tigertree-breadthfirst" << "\r\n";
	r << "Range: bytes=0-" << "\r\n";
	ComposeCommonHeaders(r);
	r << "\r\n";
	ba::async_write(*pSocket_, request_, boost::bind(&DownloaderImpl::OnHeadersSent, shared_from_this(), ba::placeholders::error));
	status_ = CHAT;
}

void DownloaderImpl::FetchFileRange(std::string uri, FileRange range)
{
	task_ = FETCH_FILE;
	range_ = range;
	timestamp_ = System::Now();
//	std::cout << "Requesting: " << uri << std::endl;
	if(range_.Empty())
	{
		System::LogAdv() << "Downloader " << endpoint_ << " has no work." << std::endl;
		DetachMe();
	}
	else
	{
		//verb.bas << "Requesting from " << pHost_->endpoint << " file range " << range_.First() << "-" << range_.Last() << verb.flush;
		std::ostream r(&streamBuf_);
		r << "GET " << uri << " HTTP/1.1" << "\r\n";
		r << "Range: bytes=" << range_ << "\r\n";
		ComposeCommonHeaders(r);
		r << "\r\n";

		ba::async_write(*pSocket_, request_, boost::bind(&DownloaderImpl::OnHeadersSent, shared_from_this(), ba::placeholders::error));
		status_ = CHAT;
	}
}

