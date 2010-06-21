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

#include "uploader.hpp"
#include "application.hpp"
#include "verbose.hpp"
#include "uploadmanager.hpp"
#include <boost/bind.hpp>
#include <stdexcept>

Uploader::Uploader( Application& app, TcpSocketPtr p, ip::Endpoint ep ):
	app_( app ),
	pSock_( p ),
	endpoint_( ep ),
	totalSent_( 0 ),
	offset_( 0 ),
	bwlimit_( false ),
	keepAlive_( false ),
	request_( 16 * 1024 )
{
	timestamp_ = time(0);
	ba::async_read_until( *pSock_, request_, "\r\n\r\n", boost::bind( &Uploader::OnRequest, shared_from_this(), ba::placeholders::error ) );
}

void Uploader::OnRequest( const bs::error_code& err )
{
	if( !err )
	{
		try { HandleRequest(); }
		catch( std::exception& e )
		{
			verb.bas << "Error in uploader " << endpoint_ << " Msg: " << e.what() << verb.flush;
			DetachMe();
		}
	}
	else if( err != ba::error::operation_aborted )
	{
		DetachMe();
	}
}

void Uploader::TranslateRequest()
{
	std::istream s( &request_ );

	std::string line;

	s >> line; //method

	if( line == "GET" ) method_ = GET;
	else if( line == "HEAD" ) method_ = HEAD;
	else throw std::runtime_error( "Unknown method" );

	s >> line; //object
	if( !starts_with( line, "/uri-res/N2R?" ) ) 
		throw std::runtime_error( "Requested uri type is not supported" );

	if( starts_with( line, "urn:" ) ) urn_ = line.substr( line.find( '?' ) );
	else throw std::runtime_error( "Urn not found" );

	fileInfo_ = app_.pShareMan->FindByUrn( urn_ ); 

	range_.Reset();

	while( getline( s, line ) && line != '\r' )
	{
		std::string value = boost::trim_copy( line.substr( line.find( ':' ) + 1 ) );
	
		if( istarts_with( line, "Connection:" ) ) 
			keepAlive_ = iequals( value, "keep-alive" );
		else if( istarts_with( "X-Nick:" ) ) 
			userName_ = value;
		else if( istarts_with( "Range:" ) )
		{
			file_offset_t first = 0;
			file_offset_t last = 0;

			int result = sscanf( value.c_str(), "bytes=%llu-%llu", &first, &last );
			if( result == 0 ) throw RequestError( BAD_RANGE, "Can't parse range" );
			if( result == 1 ) range_.SetFL( first, inf.Size() - first );
			if( result == 2 ) range_.SetFL( first, last );
		}
	}

	if( range_.Empty() ) throw RequestError( BAD_REQUEST, "Range is empty" );
	if( range_.Last() >= fileInfo_.Size() ) 
		throw std::range_error( "Range is too large" );
		
}

void Uploader::HandleRequest()
{
	std::ostream r( &response_ );

	try
	{ 
		TranslateRequest(); 
		if( fileInfo_.partial ) 
			throw BadRequest( "Partial uploads not implemented" );
		file_ = app_.pFileMan->Open( fileInfo_.Path() );
	}
	catch( BadRequest& e )
	{
		verb.bas << "Request error in uploader: " << e.what() << verb.flush;
		r << "HTTP/1.1 400 Bad request\r\n\r\n";
		status_ = CLOSING;
	}
	catch( share::NotFound& e )
	{
		verb.bas << "Request error in uploader: " << e.what() << verb.flush;
		r << "HTTP/1.1 404 Not found\r\n\r\n";
		status_ = CLOSING;
	}
	catch( std::range_error& e )
	{
		verb.bas << "Request error in uploader: " << e.what() << verb.flush;
		r << "HTTP/1.1 416 Bad range\r\n\r\n";
		status_ = CLOSING;
	}
	catch( std::runtime_error& e )
	{
		verb.bas << "Request error in uploader: " << e.what() << verb.flush;
		r << "HTTP/1.1 500 Internal server error\r\n\r\n";
		status_ = CLOSING;
	}

	if( status_ == CLOSING )
	{
		ba::async_write( *pSock_, response_, boost::bind( &Uploader::OnResponseSent, this, ba::placeholders::error ) );
		return;
	}

	if( queue_ ) verb.bas << "Actually i'm queued, but i'll serve the file anyway." << verb.flush;

	bool partial = range_.Length() < fileInfo_.Size();
	if( !partial ) r << "HTTP/1.1 200 OK";
	else r << "HTTP/1.1 206 Partial content";
	r << "\r\n";

	ComposeCommonHeaders( r );

	if( partial )
		r << "Content-Range: bytes=" << range_.First() << "-" << range_.Last() << "/" << fileInfo_.Size() << "\r\n"; 
	r << "Content-Length: " << (method == GET ? range_.Length() : 0) << "\r\n"); 
	r << "\r\n";
}

void Uploader::ComposeCommonHeaders(std::ostream& r)
{
	r << "Host: " << endpoint_ << "\r\n";
	if( keepAlive_ )
		r << "Connection: Keep-Alive" << "\r\n";
	r << "X-Features: g2/1.0" << "\r\n";
	r << "User-Agent: " << Ident::fullname << "\r\n";
	r << "Listen-IP: " << app_.pNet->SelfInfo().endpoint << "\r\n";
	r << "X-Queue: 0.1" << "\r\n";
	r << "X-Nick: " << app_.pSettings->general.userName << "\r\n";
}

void Uploader::OnTimer( std::time_t now )
{
	if( now - timestamp_ > 10 )
	{
		verb.bas << "Uploader " << endpoint_ << " stalled. Disconnecting" << verb.flush;
		Close();
		DetachMe();
	}
}

void Uploader::DetachMe(const bs::error_code& err)
{
	DetachMe();
}

void Uploader::DetachMe()
{
	Ptr me = shared_from_this();
	app_.pUploadMan->Detach( me );
}

void Uploader::Close()
{
	pSock_->close();
}

