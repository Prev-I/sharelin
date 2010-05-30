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
#include "verbose.hpp"
//#include "misc.hpp"
//#include "identity.hpp"
#include <boost/algorithm/string.hpp>
//#include <stdexcept>
#include "identity.hpp"
#include "time.hpp"
#include <assert.h>
#include "download.hpp"
#include "io.hpp"
#include "trafmanager.hpp"
#include "application.hpp"
#include "settings.hpp"

uint Downloader::instanceCount_ = 0;

Downloader::Downloader(Application& app, Download& dl, SourceHostEx::Ptr pHost, const std::string& uri):
	app_(app),
	socket_(app.io),
	download_(dl),
	pHost_(pHost),
	response_(BUFFER_SIZE),
	uri_(uri)
{
	ba::ip::tcp::endpoint asioEndpoint(ba::ip::address_v4(pHost_->endpoint.ip.Reversed()), pHost_->endpoint.port);
	socket_.async_connect(asioEndpoint, boost::bind(&Downloader::OnConnected, this, ba::placeholders::error));
	status_ = CONNECT;
	timestamp_ = Time::Now();
	++instanceCount_;
}

Downloader::~Downloader()
{
	--instanceCount_;
}

void Downloader::OnTimer()
{
	if(status_ == CONNECT && Time::Since(timestamp_) > CONNECT_EXPIRED) 
	{
		pHost_->failures++;
		DetachMe();
	}
}

void Downloader::OnConnected(const bs::error_code& err)
{
	timestamp_ = Time::Now();
	status_ = IDLE;
	download_.OnIdle(shared_from_this());
}

void Downloader::DetachMe()
{
	socket_.close();
	download_.Detach(shared_from_this());
}

void Downloader::FetchFile()
{
	/*
	status_ = FETCH_FILE;
	const file_offset_t maxLength = 256 * 1024; //TODO make it better

	if(download_.GetFileMap()->GetEmptyPart(fileRange_, maxLength, ranges_.begin(), ranges_.end()))
	{
		std::ostream r(&request_);
		r << "GET " << pHost_->uri << " HTTP/1.1" << "\r\n";
		r << "Range: bytes=" << fileRange_.FirstByte() << "-";
		if(fileRange_.Length()) r << fileRange_.LastByte();
		r << "\r\n";
		ComposeCommonHeaders(r);
		r << "\r\n";
		ba::async_write(socket_, request_, boost::bind(&Downloader::OnHeadersSent, this, ba::placeholders::error));
	}
	else
	{
		DetachMe(NOPARTS);
	}
	*/
}

void Downloader::OnHeadersSent(const bs::error_code& err)
{
	if(!err) 
		ba::async_read_until(socket_, response_, "\r\n\r\n", 
				boost::bind(&Downloader::OnHeadersReceived, this, ba::placeholders::error));
	else if(err != ba::error::operation_aborted)
	{
		verb.dev << "Downloader::OnHeadersSent error " << err.message() << verb.flush;
		pHost_->failures++;
		DetachMe();
	}
}

		
bool Downloader::HandleResponse()
{
	/*
	std::istream responseStream(&response_);
	int code;
	int line;
	if( !(responseStream >> line >> code) )
		return false;

	std::string header, value;
	while((responseStream >> header) && std::getline(responseStream, value))
	{
		if(boost::iequals(header, "X-Available-Ranges:"))
		{
			std::cout << "HANDLE ME: X-Available-Ranges: " << value << std::endl;
			*/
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
	/*

		}
		else if(boost::iequals(header, "Alt-Location:"))
		{
			std::cout << "HANDLE ME: Alt-Location: " << value << std::endl;
		}
		else if(boost::iequals(header, "X-Thex-URI"))
		{
			std::cout << "HANDLE ME: X-Thex-URI: " << value << std::endl;
		}
		else if(boost::iequals(header, "X-PerHost:"))
		{
			try { download_.SetHostMaxDownloaders(endpoint_, lexical_cast<int>(value)); }
			catch (bad_lexical_cast&) {}
		}
		else if(boost::iequals(
	}

	return true;
	*/
	/*
    374 		else if(LeftMatch(*i, "Retry-After:"))
    375 		{
      376 				sscanf(i->c_str(), "Retry-After: %d", &retry_after_);
      377 		}
    378 		else if(LeftMatch(*i, "Content-Length:"))
    379 		{
      380 			if(sscanf(i->c_str(), "Content-Length: %llu", &send_length) != 1)
      381 			{
        382 				Terminate(ERROR);
        383 				return;
        384 			}
      385 
      386 		}
    387 		else if(LeftMatch(*i, "X-Queue:"))
    388 		{
      389 			queued_ = time(0);
      390 			status_ = QUEUED;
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
      437 			status_ = TRANSFER;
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
        448 				status_ = QUEUED;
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

void Downloader::OnHeadersReceived(const bs::error_code& err)
{
	/*
	if(!err)
	{
		std::istream responseStream(&response_);
		std::string line;
		uint code;
		if(responseStream >> line >> code )
		{
			while(std::getline(responseStream, line))
			{
				std::stringstream s(line);
				std::string header;
				s >> header;
				if(boost::iequals(header, "Remote-IP:"))
				{
					std::string strIp;
					s >> strIp;
					IP::Address ip;
					if(ip.FromString(strIp))
						app_.pNet->OnMyIp(ip);
				}
				else if(boost::iequals(header, "X-Try-Hubs:"))
				{
					std::getline(s, line);
					ExtractHubs(line);
				}
			}

			if(code == 200)
			{
				std::ostream r(&request_);
				r << "GNUTELLA/0.6 200 OK\r\n";
				r << "Content-Type: application/x-gnutella2\r\n";
				r << "X-Hub: False\r\n";
				r << "\r\n";
				ba::async_write(socket_, request_, boost::bind(&G2Node::OnG2Connected, this, ba::placeholders::error));
			}
			else DetachMe();
		}
		else DetachMe();
		*/
}

void Downloader::ComposeCommonHeaders(std::ostream& ostr)
{
	ostr << "Host: " << pHost_->endpoint.ToString() << "\r\n";
	ostr << "Connection: Keep-Alive" << "\r\n";
	ostr << "X-Features: g2/1.0" << "\r\n";
	ostr << "X-Queue: 0.1" << "\r\n";
	ostr << "User-Agent: " << Ident::fullname << "\r\n";
	ostr << "Listen-IP: " << app_.pSettings->net.listenIp.value << ":" << app_.pSettings->net.listenPort << "\r\n";
	ostr << "X-Nick: " << mynick_ << "\r\n";
}

void Downloader::FetchTiger()
{
	status_ = FETCH_TIGER;
	DoRequest();
}

void Downloader::DoRequest()
{
	/*const time_t transferTime = time(0) - transfer_start_;
	uint64 maxLength = std::max(DEFAULT_LENGTH, length_);
	if(transferTime < 48)
		maxLength *= 2;
	if(transferTime > 2 * 48 && maxLength > DEFAULT_LENGTH)
		maxLength /= 2;
	*/

	//offset_ = length_ = received_ = 0;
	//buffer_.Clear();
	//traf_manager.Register(this, SocketType::DOWNLOAD);

	std::ostream r(&request_);
	if(status_ == FETCH_TIGER)
	{
		assert(HasTiger());
		r << "GET " << tigerUri_ << " HTTP/1.1" << "\r\n";
		r << "Accept: application/tigertree-breadthfirst" << "\r\n";
		r << "Range: bytes=0-" << "\r\n";
	}
	else if(status_ == FETCH_FILE)
	{
		try { pFile_->Init(ranges_.begin(), ranges_.end()); }
		catch (std::exception&)
		{
			verb.bas << "Downloader " << pHost_->endpoint.ToString() << " has no work. Disconnecting.";
			DetachMe();
			return;
		}
		
		r << "GET " << uri_ << " HTTP/1.1" << "\r\n";
		r << "Range: bytes=" << pFile_->GetRange().First() << "-" << pFile_->GetRange().Last() << "\r\n";
	}
	else assert(!"unexpected status");

	ComposeCommonHeaders(r);

	r << "\r\n";

	
	//SendString(req);
	//ModifyPollFlags(POLLIN);
}

bool Downloader::HasTiger()
{
	return !tigerUri_.empty();
}

