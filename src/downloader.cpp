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

#include "downloader.hpp"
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

using boost::lexical_cast;
using boost::bad_lexical_cast;
using boost::istarts_with;

uint Downloader::instanceCount_ = 0;

Downloader::Downloader(Download& dl, SourceHostEx::Ptr pHost):
	pSocket_(new ba::ip::tcp::socket(System::GetIo())),
	download_(dl),
	pHost_(pHost),
	response_(BUFFER_SIZE),
	pushed_(false),
	received_(0),
	status_(CONNECT)
{
	++instanceCount_;

	timestamp_ = System::Now();
	pHost_->connections++;
}

Downloader::Downloader(Download& dl, TcpSocketPtr pSocket, SourceHostEx::Ptr pHost):
	pSocket_(pSocket),
	download_(dl),
	pHost_(pHost),
	response_(BUFFER_SIZE),
	pushed_(true),
	received_(0),
	status_(CONNECT)
{
	++instanceCount_;

	timestamp_ = System::Now();
	pHost_->connections++;
}

Downloader::~Downloader()
{
	assert(status_ == CLOSED);
	--instanceCount_;
}

void Downloader::Connect()
{
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(pHost_->endpoint.address.Reversed()), pHost_->endpoint.port);
	pSocket_->async_connect(asioEndpoint, boost::bind(&Downloader::OnConnected, shared_from_this(), ba::placeholders::error));
}

void Downloader::CancelTask()
{
	if(task_ == FETCH_FILE && pFileMap_ && !myRange_.Empty())
	{
		pFileMap_->SetEmpty(myRange_);
		myRange_.Reset();
	}
}

void Downloader::Push()
{
	const GUID guid = pHost_->guid;
	if(!guid.Empty() && !pHost_->hubs.empty())
		download_.Push(guid, pHost_->hubs[rand() % pHost_->hubs.size()]);
}

void Downloader::OnTimer()
{
	if( (status_ == CHAT || status_ == CONNECT || status_ == TRANSFER) && System::Since(timestamp_) > 10 ) 
	{
		if(status_ == CONNECT)
		{
			System::LogBas() << "Download connection timeout: " << pHost_->endpoint << std::endl;
			Push();
		}
		else System::LogBas() << "Download connection stalled: " << pHost_->endpoint << std::endl;

		DetachMe();
		return;
	}

	if( status_ == TRANSFER )
	{
		if(!active_) Transfer();
	}
	else if( status_ == QUEUE )
	{
		if(System::Since(queue_.timestamp) > queue_.pollMin + 3)
		{
			status_ = IDLE;
			download_.OnIdle( shared_from_this() );
		}
	}
}

void Downloader::OnConnected(const bs::error_code& err)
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
		System::LogAdv() << "Error connecting to " << pHost_->endpoint << " " << err.message() << std::endl;
		DetachMe();
	}
}

void Downloader::DetachMe()
{
	Close();
	if(status_ == ERROR) pHost_->failures++;
	pHost_->tryAfter = System::Now() + 5 * 60;
	download_.Detach(shared_from_this());
}

void Downloader::Transfer()
{
	const file_offset_t want = std::min(myRange_.Length() - offset_, file_offset_t(1024));
	const uint reserved = System::GetTraffIn()->Use(pHost_->endpoint, want);
	if(reserved)
	{
		active_ = true;
		buffer_.resize(reserved);
		ba::async_read(*pSocket_, ba::buffer(buffer_), ba::transfer_all(), 
				boost::bind(&Downloader::OnTransfer, shared_from_this(), ba::placeholders::error));
	}
	else active_ = false;
}

void Downloader::TaskComplete()
{
	if(task_ == FETCH_FILE)
	{
		pFileMap_->SetFull(myRange_);
	}
	else if(task_ == FETCH_TIGER)
	{
		Hashes::TigerTree t;
		if(t.FromBytes(tigerBuffer_, download_.GetFileInfo().Size()))
			download_.OnTiger(t);
		else
			System::LogBas() << "Can't compose tiger tree" << std::endl;
	}
	else assert(0);

	myRange_.Reset();
	status_ = IDLE;
	download_.OnIdle(shared_from_this());
}

void Downloader::OnData()
{
	timestamp_ = System::Now();
	received_ += buffer_.size();

	if(task_ == FETCH_FILE)
		file_.Write(&buffer_[0], buffer_.size(), myRange_.Offset() + offset_);
	else if(task_ == FETCH_TIGER)
		tigerBuffer_.insert(tigerBuffer_.end(), buffer_.begin(), buffer_.end());
	else assert(0);

	offset_ += buffer_.size();
	//if(task_ == FETCH_TIGER) std::cout << offset_ << "/" << myRange_.Length() << std::endl;
	if(offset_ == myRange_.Length())
		TaskComplete();
	else 
	{
		assert(offset_ < myRange_.Length());
		Transfer();
	}
}

uint Downloader::AvrRate() const 
{
	if(status_ == TRANSFER)
	{
		std::time_t duration = System::Now() - transferStart_;
		return duration == 0 ? offset_ : offset_ / duration;
	}
	return 0;
}


void Downloader::OnTransfer(const bs::error_code& err)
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
		System::LogBas() << "Downloader " << pHost_->endpoint << " invoked error during transfer => " << err.message() << std::endl;;
		DetachMe();
	}
}

void Downloader::Close()
{
	if(status_ == CLOSED) return;
	status_ = CLOSED;
	CancelTask();
	pHost_->connections--;
	file_.Close();
	pSocket_->shutdown(ba::ip::tcp::socket::shutdown_receive);
	pSocket_->close();
}

void Downloader::OnHeadersSent(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err) 
	{
		timestamp_ = System::Now();
		ba::async_read_until(*pSocket_, response_, "\r\n\r\n", 
				boost::bind(&Downloader::OnHeadersReceived, shared_from_this(), ba::placeholders::error));
	}
	else if(err != ba::error::operation_aborted)
	{
		status_ = ERROR;
		System::LogBas() << "Downloader::OnHeadersSent error " << err.message() << std::endl;
		DetachMe();
	}
}

		
void Downloader::HandleResponse()
{
	std::istream s(&response_);
	int code;
	offset_ = 0;

	std::string header;
	if( !(s >> header >> code) )
		throw std::runtime_error("Can't parse reply code");
	getline(s, header);

	file_offset_t first = 0, last = 0, total = 0, contentLength = 0;

	while(std::getline(s, header) && header != "\r")
	{
		//std::cout << header << std::endl;
		std::string value = boost::trim_copy(header.substr(header.find(':') + 1));

		//if(task_ == FETCH_TIGER)
		//	std::cout << header << " " << header.size() << std::endl;
		//std::cout << header << " " << value << std::endl;

		if(istarts_with(header, "X-Available-Ranges:"))
		{
			std::string value;
			getline(s, value);
	//		std::cout << "HANDLE ME: " << header << " " << value << std::endl;
			/*
			ranges_.clear();
			if(!boost::istarts_with(value, "bytes")) continue;
			value.erase(0, 7);
			boost::replace_all(value, ",", " ");
			boost::replace_all(value, "-", " ");
			std::stringstream s(value);
			file_offset_t first, last;
			while((s >> first >> last) && first < last)
			{
				Range r;
				r.SetFL(first, last);
				ranges_.push_back(r);
			}
			*/

		}
		else if(istarts_with(header, "Alt-Location:"))
		{
	//		std::cout << "HANDLE ME: " << header << " " << value << std::endl;
		}
		else if(tigerUri_.empty() && istarts_with(header, "X-Thex-URI:"))
 		{
 			//urn:tree:tiger/:HEC2WDGR6DOTQ3OMICEXD5STSCYP3SWRKKGL4JY
 			std::string::size_type i = value.find("urn:tree:tiger/:");
			if(i != std::string::npos)
			{
				tigerUri_ = "/gnutella/tigertree/v3?";
				while(i < value.size() && value[i] != '&' && value[i] != ';')
					tigerUri_.push_back(value[i++]);
			}
		}
		else if(istarts_with(header, "X-PerHost:"))
		{
			uint n = lexical_cast<uint>(value);
			if( n < 4 ) pHost_->maxConnections = n;
		}
		else if(istarts_with(header, "Retry-After:"))
		{
	//		std::cout << "HANDLE ME: " << header << " " << value << std::endl;
		}
		else if(istarts_with(header, "Content-Length:"))
			contentLength = lexical_cast<file_offset_t>(value);
		else if(istarts_with(header, "X-Queue:"))
		{
			if(code == 503)
			{
				CancelTask();
				status_ = QUEUE;
				UpdateQueue(value);
			}
		}
		else if(istarts_with(header, "Content-Range:"))
		{
			if(sscanf(value.c_str(), "bytes%*c%llu-%llu/%llu", &first, &last, &total) < 3 || first > last || total == 0)
				throw std::range_error("Host provided invalid range info");
		}
		else
		{
			//std::cout << "UNKNOWN HEADER: " << header << " " << value << std::endl;
		}
	}

	switch (code)
	{
		case 200: case 206:
		{
			if(task_ == FETCH_FILE)
			{
				if(myRange_.First() != first || myRange_.Last() != last)
				{
					System::LogBas() << "Host " << pHost_->endpoint << " is forcing range " << first << "-" << last <<
						" instead of " << myRange_.First() << "-" << myRange_.Last() << std::endl;
					throw std::range_error("Forced ranges are not allowed");
				}
				//std::cout << "Getting range " << myRange_.First() << "-" << myRange_.Last() << 
				//	" from " << pHost_->endpoint << std::endl;
			}
			else
			{
				assert(task_ == FETCH_TIGER);
				if(contentLength == 0) throw std::range_error("Length of tiger tree is 0");
				if(contentLength >= 24 * 1024) throw std::range_error("Tiger tree is too large");
				myRange_.Set(0, contentLength);
				System::LogBas() << "Getting tiger tree from " << pHost_->endpoint << std::endl;

			}
			status_ = TRANSFER;
			offset_ = 0;
			timestamp_ = System::Now();
			transferStart_ = System::Now();
			buffer_.clear();

			if(response_.size() > 0)
			{
				uint n = response_.size();
				buffer_.reserve(n);
				while(n --> 0 ) buffer_.push_back(s.get());
				OnData();
			}
			else Transfer();

			break;
		}
		case 503:
 		{
			System::LogBas() << "Host " << pHost_->endpoint << " busy to upload.";
			if(status_ == QUEUE) System::Log() << " Waiting in queue " << queue_.pos << " of " << queue_.total;
			System::Log() << std::endl;
			if(status_ != QUEUE) throw std::runtime_error("Refused");
			break;
		}
		default: throw std::runtime_error("Refused");
	}
	/*
    387 		else if(LeftMatch(*i, "X-Queue:"))
    388 		{
      389 			queued_ = time(0);
      390 			task_ = QUEUED;
      391 			UpdateQueue(*i);
      392 		}
    393 		else if(LeftMatch(*i, "Content-Range: bytes"))
    394 		{
      395 			int64 left, right;
      396 			if(sscanf(i->c_str(), "Content-Range: bytes%*c%llu-%llu/%llu", &left, &right, &total_) < 3 || left > right || total_ == 0){
        397 				verb.fix << "Bad reply: " << *i << verb.flush;
        398 				Terminate(ERROR);
        399 				return;
        400 			}
      401 
      402 			send_offset = left;
      403 			send_length = right - left + 1;
      404 			if(length_ == 0) length_ = send_length;
      405 		}
    406 	}
  407 
  408 	switch (reply_code)
  409 	{
    410 		case 200: case 206:
    411 		{
      412 			if(task_ == FILE && (send_offset != offset_ || send_length != length_))
      413 			{
        414 				std::stringstream msg;
        415 				msg << "Downloader is forcing not requested range: " << send_offset << "-" << send_offset + send_length - 1 << ".";
        416 				CancelPart();
        417 				offset_ = send_offset;
        418 				length_ = send_length;
        419 				if(download_->GetFileMap()->AllowEmptyPart(offset_, length_))
        420 				{
	  421 					msg << " Accepting.";
	  422 					verb.adv << msg.str() << verb.flush;
	  423 				}
        424 				else
        425 				{
	  426 					offset_ = 0;
	  427 					length_ = 0;
	  428 					msg << " Rejecting.";
	  429 					verb.adv << msg.str() << verb.flush;
	  430 					Terminate(ERROR);
	  431 					return;
	  432 				}
        433 			}
      434 			offset_ = send_offset;
      435 			length_ = send_length;
      436 			transfer_start_ = time(0);
      437 			task_ = TRANSFER;
      438 		}
    439 		break;
    440 		case 503:
    441 		{
      442 			if(task_ == FILE)
      443 				CancelPart();
      444 
      445 			std::string str_busy = "Host " + AddrToStr(address_) + " busy to upload.";
      446 			if(queued_)
      447 			{
        448 				task_ = QUEUED;
        449 				str_busy += " Waiting in queue " + ToString(queue_.pos) + " of " + ToString(queue_.total);
        450 				verb.bas << str_busy << verb.flush;
        451 			}
      452 			else
      453 			{
        454 				verb.bas << str_busy << verb.flush;
        455 				Terminate(BUSY);
        456 				return;
        457 			}
      458 		}
    459 		break;
    460 		default:
    461 			verb.adv << IpToStr(GetHostIp()) << ": " << lines[0] << verb.flush;
    462 			Terminate(NOFILE);
    463 			return;
    464 	}
  472 	reply_buf_.clear();
  473 	received_ = 0;
 */ 
}

void Downloader::UpdateQueue(const std::string& info)
{
	queue_.timestamp = System::Now();
	std::vector< std::string > v;
	boost::split(v, info, boost::is_any_of(","));
	for(uint i = 0; i < v.size(); ++i)
	{
		if(v[i].empty()) continue;
		std::sscanf(v[i].c_str(), "position=%d", &queue_.pos);
		std::sscanf(v[i].c_str(), "length=%d", &queue_.total);
		std::sscanf(v[i].c_str(), "pollMin=%d", &queue_.pollMin);
		std::sscanf(v[i].c_str(), "pollMax=%d", &queue_.pollMax);
	}
}

void Downloader::OnHeadersReceived(const bs::error_code& err)
{
	if(status_ == CLOSED) return;

	if(!err)
	{
		try { HandleResponse(); }
		catch (std::exception& e)
		{
			System::LogBas() << "Error in downloader " << pHost_->endpoint << " => " << e.what() << std::endl; 
			DetachMe();
		}
	}
	else if (err != ba::error::operation_aborted)
	{
		status_ = ERROR;
		System::LogBas() << "Error during headers receive in " << pHost_->endpoint << " => " << err.message() << std::endl;
		DetachMe();
	}
}

void Downloader::ComposeCommonHeaders(std::ostream& ostr)
{
	ostr << "Host: " << pHost_->endpoint.ToString() << "\r\n";
	ostr << "Connection: Keep-Alive" << "\r\n";
	ostr << "X-Features: g2/1.0" << "\r\n";
	ostr << "User-Agent: " << Ident::fullname << "\r\n";
	ostr << "Listen-IP: " << System::GetEndpoint() << "\r\n";
	ostr << "X-Queue: 0.1" << "\r\n";
	ostr << "X-Nick: " << System::GetSettings()->general.userName << "\r\n";
}

void Downloader::FetchTiger()
{
	task_ = FETCH_TIGER;
	tigerBuffer_.clear();
	assert(HasTiger());
	timestamp_ = System::Now();
	System::LogBas() << "Requesting tiger tree from " << pHost_->endpoint << std::endl;
	std::ostream r(&request_);
	r << "GET " << tigerUri_ << " HTTP/1.1" << "\r\n";
	r << "Accept: application/tigertree-breadthfirst" << "\r\n";
	r << "Range: bytes=0-" << "\r\n";
	ComposeCommonHeaders(r);
	r << "\r\n";
	ba::async_write(*pSocket_, request_, boost::bind(&Downloader::OnHeadersSent, shared_from_this(), ba::placeholders::error));
	status_ = CHAT;
}

void Downloader::FetchFile(std::string uri, SharedFile file, FileMapPtr p)
{
	task_ = FETCH_FILE;
	file_ = file;
	pFileMap_ = p;
	myRange_ = pFileMap_->GetEmptyRange(ranges_.begin(), ranges_.end());
	timestamp_ = System::Now();
//	std::cout << "Requesting: " << uri << std::endl;
	if(!pHost_->uri.empty()) uri = pHost_->uri;
	if(myRange_.Empty())
	{
		System::LogBas() << "Downloader " << pHost_->endpoint << " has no work." << std::endl;
		DetachMe();
	}
	else
	{
		//verb.bas << "Requesting from " << pHost_->endpoint << " file range " << myRange_.First() << "-" << myRange_.Last() << verb.flush;
		pFileMap_->SetActive(myRange_);
		std::ostream r(&request_);
		r << "GET " << uri << " HTTP/1.1" << "\r\n";
		r << "Range: bytes=" << myRange_.First() << "-" << myRange_.Last() << "\r\n";
		ComposeCommonHeaders(r);
		r << "\r\n";

		ba::async_write(*pSocket_, request_, boost::bind(&Downloader::OnHeadersSent, shared_from_this(), ba::placeholders::error));
		status_ = CHAT;
	}
}

