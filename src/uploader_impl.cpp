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

#include <stdexcept>

#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>

#include "uploader_impl.hpp"
#include "system.hpp"
#include "uploadmanager.hpp"
#include "sharemanager.hpp"
#include "filemanager.hpp"
#include "app.hpp"
#include "settings.hpp"
#include "gatekeeper.hpp"
#include "trafmanager.hpp"
#include "security.hpp"
#include "uploadfilebuffer.hpp"
#include "type2stream.hpp"
#include "history.hpp"
#include "log.hpp"

using boost::istarts_with;
using boost::starts_with;
using boost::trim_copy;
using boost::iequals;

namespace {

const uint BULK_SIZE = 4096;
const uint MIN_AVERAGE = 10;
const std::time_t TRANSFER_TIMEOUT = BULK_SIZE / MIN_AVERAGE;

}

UploaderImp::UploaderImp(Gatekeeper* pGatekeeper):
	endpoint_(pGatekeeper->GetEndpoint()),
	requestBuf_(16 * 1024),
	transferStarted_(0),
	bwlimit_(false),
	status_(IDLE)
{
	pGatekeeper->ReleaseSocket(pSock_);
	timestamp_ = time(0);
	std::ostreambuf_iterator<char> out(&requestBuf_);
	std::copy(pGatekeeper->Message().begin(), pGatekeeper->Message().end(), out);
	//pGatekeeper->CopyRequest(out);
}

UploaderImp::~UploaderImp()
{
	assert(status_ == CLOSED);
}

void UploaderImp::Start()
{
	logger::dev << "Starting uploader " << endpoint_ << std::endl;
	timestamp_ = System::Now();
	HandleRequest();
}

void UploaderImp::OnRequest( const bs::error_code& err )
{
	if(status_ == CLOSED) return;

	if( !err )
	{
		HandleRequest();
		timestamp_ = System::Now();
	}
	else if( err != ba::error::operation_aborted )
	{
		logger::dev << "Uploader::OnRequest " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void UploaderImp::TranslateRequest()
{
	request_.range.Reset();

	std::istream s( &requestBuf_ );

	std::string line;

	s >> line; //method

	if( line == "GET" ) request_.method = G2::HttpRequest::GET;
	else if( line == "HEAD" ) request_.method = G2::HttpRequest::HEAD;
	else throw Unhandled(400, "Unknown method" );

	s >> line; //object
	if( !starts_with( line, "/uri-res/N2R?" ) ) 
		throw Unhandled(400, "Requested uri type is not supported");

	request_.urn = line.substr(line.find('?') + 1);

	while( std::getline( s, line ) && line != "\r" )
	{
		std::string value = boost::trim_copy( line.substr( line.find( ':' ) + 1 ) );
	
		if( istarts_with( line, "Connection:" ) ) 
			request_.keepAlive = iequals( value, "keep-alive" );
		else if( istarts_with( line, "X-Nick:" ) ) 
			request_.nick = value;
		else if(istarts_with(line, "User-Agent:") && request_.client != value)
		{
			request_.client = value;
			if(System::GetSecurity()->AgentRestricted(request_.client))
				throw Unhandled(403, "Client software is restricted");
		}
		else if( istarts_with( line, "Range:" ) )
		{
			file_offset_t first = 0;
			file_offset_t last = 0;

			int result = sscanf( value.c_str(), "bytes=%llu-%llu", &first, &last );
			if( result == 0 ) throw Unhandled(416, "Couldn't parse range");
			if( result == 1 ) request_.range.SetBoundary( first, fileInfo_.Size() - 1);
			if( result == 2 ) request_.range.SetBoundary( first, last );
		}
	}

	if( request_.range.Empty() ) throw std::range_error( "Range is empty" );
}

void UploaderImp::StartSession(std::ostream& r)
{
	assert(!pBuffer_);

	if( qinfo_.Enqueued() )
	{
		status_ = QUEUED;
		logger::adv << "Queuing uploader " << endpoint_ << ": " << qinfo_.position << " of " << qinfo_.length << std::endl;
		r << "HTTP/1.1 503 Busy queued\r\n";
		ComposeCommonHeaders(r);
		r << qinfo_.Header() << "\r\n";
		r << "Content-Length: 0\r\n";
	}
	else
	{
		logger::dev << "Starting data transfer to " << endpoint_ << std::endl;
		status_ = TRANSFER;
		if(request_.method == G2::HttpRequest::GET)
		{
			SharedFile f = System::GetFileMgr()->Open( fileInfo_.Path(), fio::read );
			pBuffer_.reset(new UploadFileBuffer(f, request_.range));
			pBuffer_->Reserve(RESERVED_BUFFER_SIZE);
		}

		bool partial = request_.range.Length() < fileInfo_.Size();
		if( !partial ) r << "HTTP/1.1 200 OK";
		else r << "HTTP/1.1 206 Partial content";
		r << "\r\n";

		ComposeCommonHeaders( r );

		if( partial ) r << "Content-Range: bytes=" << request_.range << "/" << fileInfo_.Size() << "\r\n"; 
		r << "Content-Length: " << (request_.method == G2::HttpRequest::GET ? request_.range.Length() : 0) << "\r\n"; 

		transferStarted_ = System::Now();
	}
}

void UploaderImp::ProcessRequest()
{
	const G2::HttpRequest lastRequest = request_;
	const std::string lastFile = fileInfo_.Lock() ? fileInfo_.Path() : std::string();
	logger::dev << "Processing uploading request from " << endpoint_ << std::endl;
 
	TranslateRequest(); 

	fileInfo_ = System::GetShareMgr()->GetByUrn( request_.urn ); 
	if( fileInfo_.Partial() ) 
		throw Unhandled(500, "Partial uploads not implemented");

	if(lastRequest.urn != request_.urn)
	{
		logger::bas << "Host " << endpoint_ << " requested file: " << fileInfo_.Name() << std::endl;

		trafmet_.Reset();

		if(!lastFile.empty() && trafmet_.Transferred())
			System::GetHistory()->Add(History::Upload(lastRequest.nick, lastFile, lastRequest.client, trafmet_.Transferred(), endpoint_));

		fileInfo_.IncreaseRequests();
	}

	if( request_.range.Last() >= fileInfo_.Size() ) 
		throw Unhandled(416, "Range is too large" );
}

void UploaderImp::HandleRequest()
{
	//range_.Reset();
//	offset_ = 0;
	request_.keepAlive = true;

	std::ostream r( &responseBuf_ );

	try
	{
		try
		{ 
			if(status_ == QUEUED && System::Now() - timestamp_ < std::time_t(qinfo_.pollMin))
				throw Unhandled(503, "Polling too often");


			ProcessRequest();
			StartSession( r );
		}
		catch(Unhandled& e)
		{
			r << "HTTP/1.1 " << e.Status() << " " << e.what() << "\r\n";
			throw;
		}
		catch( std::exception& e )
		{
			r << "HTTP/1.1 500 Internal server error\r\n";
			throw;
		}
	}
	catch(std::exception& e)
	{
		logger::bas << "Request error in uploader " << endpoint_ << " " << e.what() << std::endl;
		status_ = CLOSING;
	}

	r << "\r\n";

	ba::async_write( *pSock_, responseBuf_, boost::bind( &UploaderImp::OnResponseSent, shared_from_this(), ba::placeholders::error ) );

}

void UploaderImp::OnResponseSent( const bs::error_code& err )
{
	if(status_ == CLOSED) return;

	if(!err && status_ != CLOSING && fileInfo_.Lock())
	{
		if(status_ == TRANSFER && request_.method == G2::HttpRequest::GET)
		{
			logger::dev << "Sending range " << pBuffer_->GetRange() << " of " << fileInfo_.Name() << " to " << endpoint_ << std::endl;
			Transfer();

		}
		else 
		{
			if(status_ == TRANSFER)
			{
				assert(request_.method == G2::HttpRequest::HEAD);
				status_ = IDLE;
				logger::dev << "Uploader " << endpoint_ << " received HEAD reply containing range " 
					<< request_.range << " of " << fileInfo_.Name() << " to " << endpoint_ << std::endl;
			}
			else assert(status_ == QUEUED);
			ba::async_read_until( *pSock_, requestBuf_, "\r\n\r\n", boost::bind( &UploaderImp::OnRequest, shared_from_this(), ba::placeholders::error ) );
		}
	}
	else if(err != ba::error::operation_aborted)
	{
		if( status_ != CLOSING )
		{
			if(!fileInfo_.Lock()) 
				logger::dev << "Terminating upload to " << endpoint_ << " => File is no longer available" << std::endl;
			else logger::dev << "Uploader::OnResponseSent " << endpoint_ << " error => " << err.message() << std::endl;
		}
		DetachMe();
	}
}

void UploaderImp::Transfer()
{
	timestamp_ = System::Now();

	assert(pBuffer_);
	const file_offset_t want = std::min(pBuffer_->BytesLeft(), BULK_SIZE); 
	const uint reserved = System::GetTraffOut()->Use(endpoint_, want);

	if(reserved)
	{
		bwlimit_ = false;
		outData_.resize(reserved);
		try{ pBuffer_->Read(outData_.begin(), reserved); }
		catch(AsyncFile::Error& err)
		{
			logger::bas << "File reading error in uploader: " << err.what() << std::endl;
			throw;
		}

		trafmet_.Add(outData_.size());
		//totalSent_ += outData_.size();

		ba::async_write( *pSock_, ba::buffer( outData_ ), boost::bind( &UploaderImp::OnTransfer, shared_from_this(), ba::placeholders::error ) );
	}
	else bwlimit_ = true;
}

void UploaderImp::OnTransfer( const bs::error_code& err )
{
	if(status_ == CLOSED) return;

	if(!err && fileInfo_.Lock())
	{
		timestamp_ = System::Now();
		assert(pBuffer_);
		if(pBuffer_->AtEnd())
		{
			status_ = IDLE;
			logger::dev << "Range " << request_.range << " of " << fileInfo_.Name() << " has been transferred to " << endpoint_ << std::endl;
			pBuffer_.reset();

			if(!request_.keepAlive)
			{
				logger::bas << "Disconnecting uploader " << endpoint_ << " => connection: close" << std::endl;
				DetachMe();
				return;
			}

			ba::async_read_until( *pSock_, requestBuf_, "\r\n\r\n", boost::bind( &UploaderImp::OnRequest, shared_from_this(), ba::placeholders::error ) );
		}
		else
		{
			//assert( offset_ < range_.Length() );
			try { Transfer(); }
			catch( std::exception& )
			{
				DetachMe();
				return;
			}
		}
	}
	else if( err != ba::error::operation_aborted )
	{
		if(!fileInfo_.Lock()) 
			logger::dev << "Terminating upload to " << endpoint_ << " => File is no longer available" << std::endl;
		else logger::bas << "Uploader::OnTransfer " << endpoint_ << " error => " << err.message() << std::endl;
		DetachMe();
	}
}

void UploaderImp::ComposeCommonHeaders(std::ostream& r)
{
	r << "Host: " << endpoint_ << "\r\n";
	if( request_.keepAlive ) r << "Connection: Keep-Alive" << "\r\n";
	r << "X-Features: g2/1.0" << "\r\n";
	r << "User-Agent: " << App::fullname << "\r\n";
	r << "Listen-IP: " << System::SelfEndpoint() << "\r\n";
	r << "X-Nick: " << System::GetSettings()->general.userName << "\r\n";
}

void UploaderImp::OnTimer( std::time_t now )
{
	trafmet_.Update( now );

	try
	{
		const std::time_t timeout = (status_ == QUEUED ? System::GetSettings()->net.pollMax : TRANSFER_TIMEOUT);

		if( now - timestamp_ > timeout )
		{
			logger::bas 
				<< "Uploader " << endpoint_ << " stalled (" << timeout << "). "  
				<< "Status: " << (status_ == QUEUED ? "queued" : "transfer") << ". ";
			if(status_ == TRANSFER && request_.method == G2::HttpRequest::GET)
			{
				assert(pBuffer_);
				logger::bas << "Range: " << request_.range << ". ";
			}
			logger::bas << std::endl;

			Close();
			DetachMe();
			return;
		}

		if(bwlimit_ && status_ == TRANSFER) Transfer();
	}
	catch(std::exception& err)
	{
		logger::bas << "Exception in uploader " << endpoint_ << " => " << err.what() << std::endl;
		Close();
		DetachMe();
	}
}

void UploaderImp::DetachMe()
{
	Close();
	Ptr me = shared_from_this();
	System::GetUploadMgr()->Detach( me );
}

void UploaderImp::Close()
{
	if(fileInfo_.Lock() && trafmet_.Transferred())
		System::GetHistory()->Add(History::Upload(request_.nick, fileInfo_.Path(), request_.client, trafmet_.Transferred(), endpoint_));

	if(status_ != CLOSED)
	{
		bs::error_code e;
		if(pSock_->is_open()) pSock_->close(e);
		if(e) logger::bas << "Error during closing socket in uploader" << std::endl;
		//if(!file_.IsClosed()) file_.Close();
		status_ = CLOSED;
	}
}

