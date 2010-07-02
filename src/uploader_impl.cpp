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

#include "uploader_impl.hpp"
#include "system.hpp"
#include "uploadmanager.hpp"
#include <boost/bind.hpp>
#include <stdexcept>
#include <boost/algorithm/string.hpp>
#include "sharemanager.hpp"
#include "filemanager.hpp"
#include "identity.hpp"
#include "settings.hpp"
#include "gatekeeper.hpp"
#include "traflimit.hpp"

using boost::istarts_with;
using boost::starts_with;
using boost::trim_copy;
using boost::iequals;

UploaderImp::UploaderImp(TcpSocketPtr p, ip::Endpoint ep):
	pSock_( p ),
	endpoint_( ep ),
	totalSent_( 0 ),
	offset_( 0 ),
	bwlimit_( false ),
	keepAlive_( false ),
	request_( 16 * 1024 ),
	status_( IDLE ),
	transferStarted_(0)
{
	timestamp_ = time(0);
	ba::async_read_until( *pSock_, request_, "\r\n\r\n", boost::bind( &UploaderImp::OnRequest, shared_from_this(), ba::placeholders::error ) );
}

UploaderImp::UploaderImp(const Gatekeeper* pGatekeeper):
	pSock_(pGatekeeper->GetSocketPtr()),
	endpoint_(pGatekeeper->Address()),
	totalSent_(0),
	offset_(0),
	bwlimit_(false),
	keepAlive_(false),
	request_(16 * 1024),
	status_(IDLE)
{
	timestamp_ = time(0);
	std::ostreambuf_iterator<char> out(&request_);
	pGatekeeper->CopyRequest(out);
	HandleRequest();
//	std::istreambuf_iterator<char> i(&(pGatekeeper->GetBuffer()));
	//request_ << pGatekeeper->GetBuffer();
//	ba::async_read_until( *pSock_, request_, "\r\n\r\n", boost::bind( &Uploader::OnRequest, shared_from_this(), ba::placeholders::error ) );
}

uint UploaderImp::AvrRate() const
{
	if(status_ == TRANSFER)
	{
		const std::time_t duration = System::Now() - transferStarted_;
		return duration == 0 ? offset_ : offset_ / duration;
	}

	return 0;
}

void UploaderImp::OnRequest( const bs::error_code& err )
{
	if( !err )
	{
		timestamp_ = time( 0 );
		HandleRequest();
	}
	else if( err != ba::error::operation_aborted )
	{
		DetachMe();
	}
}

void UploaderImp::TranslateRequest()
{
	std::istream s( &request_ );

	std::string line;

	s >> line; //method

	if( line == "GET" ) method_ = GET;
	else if( line == "HEAD" ) method_ = HEAD;
	else throw BadRequest( "Unknown method" );

	s >> line; //object
	if( !starts_with( line, "/uri-res/N2R?" ) ) 
		throw BadRequest( "Requested uri type is not supported" );

	std::string last = urn_;
	urn_ = line.substr(line.find('?') + 1);

	fileInfo_ = System::GetShare()->GetByUrn( urn_ ); 

	if(last != urn_)
	{
		System::LogBas() << "Host " << endpoint_ << " requested file: " << fileInfo_.Name() << std::endl;
	}

	while( std::getline( s, line ) && line != "\r" )
	{
		std::string value = boost::trim_copy( line.substr( line.find( ':' ) + 1 ) );
	
		if( istarts_with( line, "Connection:" ) ) 
			keepAlive_ = iequals( value, "keep-alive" );
		else if( istarts_with( line, "X-Nick:" ) ) 
			nick_ = value;
		else if( istarts_with( line, "Range:" ) )
		{
			file_offset_t first = 0;
			file_offset_t last = 0;

			int result = sscanf( value.c_str(), "bytes=%llu-%llu", &first, &last );
			if( result == 0 ) throw BadRequest( "Can't parse range" );
			if( result == 1 ) range_.SetBoundary( first, fileInfo_.Size() - 1);
			if( result == 2 ) range_.SetBoundary( first, last );
		}
	}

	if( range_.Empty() ) throw std::range_error( "Range is empty" );
//	std::cout << range_.Last() << " " << fileInfo_.Size() << std::endl;
	if( range_.Last() >= fileInfo_.Size() ) 
		throw std::range_error( "Range is too large" );
}

void UploaderImp::HandleRequest()
{
	range_.Reset();
	offset_ = 0;

	std::ostream r( &response_ );

	try
	{ 
		TranslateRequest(); 
		if( fileInfo_.Partial() ) 
			throw BadRequest( "Partial uploads not implemented" );
		file_ = System::GetFileManager()->Open( fileInfo_.Path(), fio::read );
	}
	catch( BadRequest& e )
	{
		System::LogBas() << "Request error in uploader: " << e.what() << std::endl;
		r << "HTTP/1.1 400 Bad request\r\n\r\n";
		status_ = CLOSE;
	}
	catch( share::NotFound& e )
	{
		System::LogBas() << "Request error in uploader: " << e.what() << std::endl;
		r << "HTTP/1.1 404 Not found\r\n\r\n";
		status_ = CLOSE;
	}
	catch( std::range_error& e )
	{
		System::LogBas() << "Request error in uploader: " << e.what() << std::endl;
		r << "HTTP/1.1 416 Bad range\r\n\r\n";
		status_ = CLOSE;
	}
	catch( std::exception& e )
	{
		System::LogBas() << "Request error in uploader: " << e.what() << std::endl;
		r << "HTTP/1.1 500 Internal server error\r\n\r\n";
		status_ = CLOSE;
	}

	if( status_ == CLOSE )
	{
		ba::async_write( *pSock_, response_, boost::bind( &UploaderImp::OnResponseSent, this, ba::placeholders::error ) );
		return;
	}

	if( queue_ ) System::LogBas() << "Actually i'm queued, but i'll serve the file anyway." << std::endl;

	bool partial = range_.Length() < fileInfo_.Size();
	if( !partial ) r << "HTTP/1.1 200 OK";
	else r << "HTTP/1.1 206 Partial content";
	r << "\r\n";

	ComposeCommonHeaders( r );

	if( partial )
		r << "Content-Range: bytes=" << range_.First() << "-" << range_.Last() << "/" << fileInfo_.Size() << "\r\n"; 
	r << "Content-Length: " << (method_ == GET ? range_.Length() : 0) << "\r\n"; 
	r << "\r\n";

	status_ = TRANSFER;
	transferStarted_ = System::Now();

	ba::async_write( *pSock_, response_, boost::bind( &UploaderImp::OnResponseSent, this, ba::placeholders::error ) );
}

void UploaderImp::OnResponseSent( const bs::error_code& err )
{
	if( !err && status_ != CLOSE )
	{
		assert( status_ == TRANSFER );
		System::LogBas() << "Sending range " << range_.First() << "-" << range_.Last() << " of " << fileInfo_.Name() << " to " << endpoint_ << std::endl;
		Transfer();
	}
	else if( err != ba::error::operation_aborted )
	{
		if( status_ != CLOSE )
			System::LogBas() << "Error in uploader " << endpoint_ << " " << err.message() << std::endl;
		DetachMe();
	}
}

void UploaderImp::Transfer()
{
	timestamp_ = time(0);
	if( System::GetTraffOut()->Amount() )
	{
		bwlimit_ = false;
		file_offset_t want = std::min( range_.Length() - offset_, file_offset_t( 1024 ) ); 
		want = System::GetTraffOut()->Use(want);
		buffer_.resize( want );
		try{ file_.Read( &buffer_[0], buffer_.size(), range_.Offset() + offset_ ); }
		catch(AsyncFile::Error& err)
		{
			System::LogBas() << "File reading error in uploader: " << err.what() << std::endl;
			throw;
		}

		offset_ += buffer_.size();
		totalSent_ += buffer_.size();

		ba::async_write( *pSock_, ba::buffer( buffer_ ), boost::bind( &UploaderImp::OnTransfer, this, ba::placeholders::error ) );
	}
	else bwlimit_ = true;
}

void UploaderImp::OnTransfer( const bs::error_code& err )
{
	if( !err )
	{
		if( offset_ == range_.Length() ) 
		{
			status_ = IDLE;
			if(!keepAlive_) 
			{
				System::LogBas() << "Upload request completed for " << endpoint_ << std::endl;
				DetachMe();
				return;
			}

			ba::async_read_until( *pSock_, request_, "\r\n\r\n", boost::bind( &UploaderImp::OnRequest, shared_from_this(), ba::placeholders::error ) );
		}
		else
		{
			assert( offset_ < range_.Length() );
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
		System::LogBas() << "Error in uploader " << endpoint_ << " " << err.message() << std::endl;
	}
}

void UploaderImp::ComposeCommonHeaders(std::ostream& r)
{
	r << "Host: " << endpoint_ << "\r\n";
	if( keepAlive_ )
		r << "Connection: Keep-Alive" << "\r\n";
	r << "X-Features: g2/1.0" << "\r\n";
	r << "User-Agent: " << Ident::fullname << "\r\n";
	r << "Listen-IP: " << System::GetEndpoint() << "\r\n";
	r << "X-Queue: 0.1" << "\r\n";
	r << "X-Nick: " << System::GetSettings()->general.userName << "\r\n";
}

void UploaderImp::OnTimer( std::time_t now )
{
	try
	{

		if( now - timestamp_ > 10 )
		{
			System::LogBas() << "Uploader " << endpoint_ << " stalled. Disconnecting" << std::endl;
			Close();
			DetachMe();
			return;
		}

		if( bwlimit_ ) Transfer();
	}
	catch(std::exception& err)
	{
		Close();
		DetachMe();
	}
}

void UploaderImp::DetachMe()
{
	Ptr me = shared_from_this();
	System::GetUploads()->Detach( me );
}

void UploaderImp::Close()
{
	pSock_->close();
}

