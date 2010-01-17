/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "webuiclient.hpp"
#include "webuiserver.hpp"
#include <boost/algorithm/string.hpp>
#include <iostream>
#include "settings.hpp"
#include <ui/command.hpp>
#include "verbose.hpp"
#include "uiport.hpp"
#include "uimanager.hpp"
#include "ui/template.hpp"
#include "filesystem.hpp"
#include "mappedfile/mfsource.hpp"
#include "misc/time.hpp"

extern Settings settings;
extern Verbose verb;

using MappedFile::Source;

WebUIClient::WebUIClient(ba::io_service& io, WebUIServer& server, UIPort& uiport):
	socket_(io), server_(server), uiport_(uiport), request_(REQUEST_SIZE), uploader_(io, socket_)
{
}

void WebUIClient::Start()
{
	ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
}

void WebUIClient::OnHeader(const bs::error_code& err)
{
	std::cout << "Reading headers" << std::endl;
	if(!err)
	{
		uint contentLength = 0;
		std::istream r(&request_);
		std::string reqType, reqProto;
		fileOffset_ = 0;
		fileLength_ = 0;
		if(r >> reqType >> object_ >> reqProto)
		{
			std::string line;
			while(getline(r, line))
			{
				std::stringstream s(line);
				std::string field;
				s >> field;
				if(boost::iequals(field, "Connection:"))
				{
					boost::to_lower(line);
					keepAlive_ = line.find("keep-alive") != std::string::npos ? Time::Now() : 0;
				}
				if(boost::iequals(field, "content-length:"))
					s >> contentLength;
			}

			if(contentLength > REQUEST_SIZE) DetachMe();
			else if(contentLength > 0)
				ba::async_read(socket_, request_, ba::transfer_at_least(contentLength), 
						boost::bind(&WebUIClient::OnContent, this, ba::placeholders::error));
			else OnRequest();
		}
		else DetachMe();
	}
	else 
	{
		std::cout << err.message() << std::endl;
		DetachMe();
	}
}

void WebUIClient::DetachMe()
{
	server_.Detach(shared_from_this());
}

void WebUIClient::OnContent(const bs::error_code& err)
{
	if(!err)
	{
		std::istream r(&request_);
		std::string line;
		getline(r, line);
		object_.push_back(object_.find("?") == std::string::npos ? '?' : '&' );
		object_ += line;
		OnRequest();
	}
	else DetachMe();
}

void WebUIClient::OnRequest()
{
	verb.adv << "WebUI request: " << object_ << verb.flush;

	try
	{
		if(boost::starts_with(object_, "/img"))
		{
			object_.insert(0, settings.general.appHome + "/webui/default");
			ServeFile();
		}
		else
			HandleCommand();

	}
	catch(UI::Command::Error& err)
	{
		verb.bas << "WebUI: " << err.what() << verb.flush;
	}
}

void WebUIClient::ServeFile()
{
	//std::cout << "serving file: " << object_ << std::endl;
	std::ostream r(&response_);

	bool good = false;
	if(object_.find("..") != std::string::npos)
		r << "404 Not Found\r\n";
	else
	{
		if(FileSystem::Exists(object_))
		{
		//	std::cout << "File EXISTS: " << object_ << std::endl;
			r << "HTTP/1.1 200 OK\r\n";
			const std::string ext = FileSystem::Extension(object_);
			if(boost::iequals(ext, "png"))
				r << "Content-Type: image/png\r\n";
			else if(boost::iequals(ext, "css"))
				r << "Content-Type: text/html\r\n";
			else
				r << "Content-Type: application/octet-stream\r\n";
			
			fileLength_ = fileLength_ > 0 ? fileLength_ : FileSystem::FileSize(object_);
			r << "Content-Length: " << fileLength_ << "\r\n";
			good = true;
		}
		else
			r << "404 Not Found\r\n";
	}

	if(keepAlive_) 
	{
		r << "Keep-Alive: " << ALIVE_TIME << "\r\n";
		keepAlive_ = Time::Now() + ALIVE_TIME;
	}

	r << "\r\n";
	
	//std::cout << "Sending reply" << std::endl;
	if(good)
		ba::async_write(socket_, response_, boost::bind(&WebUIClient::FileHeaderSent, this, ba::placeholders::error));
	else
		ba::async_write(socket_, response_, boost::bind(&WebUIClient::TransferComplete, this, ba::placeholders::error));
}

void WebUIClient::FileHeaderSent(const bs::error_code& err)
{
	if(!err)
	{
		Source::Ptr pFile = Source::Ptr(new Source(object_));
		if(pFile->Opened())
		{
			uploader_.Init(pFile, fileOffset_, fileLength_);
			uploader_.Send(boost::bind(&WebUIClient::TransferComplete, this, ba::placeholders::error));
		}
		else
			DetachMe();
	}
	else
		DetachMe();
}

void WebUIClient::HandleCommand()
{
	using namespace UI;

	if(!object_.empty())
		object_.erase(0, 1);

	if(object_.empty()) 
		object_ = StaticName::ToString(Tag::home);

	UI::Command cmd;
	
	std::string::size_type cmdSepPos = object_.find('?');
	if(cmdSepPos == std::string::npos)
		cmd.FromString(object_);
	else
		cmd.FromString(object_.substr(0, cmdSepPos), object_.substr(cmdSepPos + 1));

	const std::string root = settings.general.appHome + "/webui/default";

	UIManager ui(uiport_, root);
	std::string result;
	ui.Do(cmd, result);
	std::cout << result << std::endl;
	content_.clear();
	content_.reserve(result.size());
	std::copy(result.begin(), result.end(), std::back_inserter(content_));

	std::ostream r(&response_);
	r << "HTTP/1.1 200 OK\r\n";
	r << "Content-Type: text/html\r\n";
	r << "Content-Length: " << content_.size() << "\r\n";
	if(keepAlive_) 
	{
		r << "Keep-Alive: 60\r\n";
		keepAlive_ = Time::Now() + ALIVE_TIME;
	}
	r << "\r\n";

	ba::async_write(socket_, response_, boost::bind(&WebUIClient::PageHeaderSent, this, ba::placeholders::error));
}

void WebUIClient::PageHeaderSent(const bs::error_code& err)
{
	if(!err)
	{
		if(content_.empty())
			TransferComplete(err);
		else
			ba::async_write(socket_, ba::buffer(content_), boost::bind(&WebUIClient::TransferComplete, this, ba::placeholders::error));
	}
	else
		server_.Detach(shared_from_this());
}


void WebUIClient::TransferComplete(const bs::error_code& err)
{
	if(!err && keepAlive_ >= Time::Now())
		ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
	else
		server_.Detach(shared_from_this());
}

