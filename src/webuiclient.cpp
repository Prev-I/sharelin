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

#include "webuiclient.hpp"
#include "webuiserver.hpp"
#include <boost/algorithm/string.hpp>
#include <iostream>
#include "settings.hpp"
#include "ui/command.hpp"
#include "webuicontrol.hpp"
#include "ui/template.hpp"
#include "filesystem.hpp"
#include "asyncfile.hpp"
#include "system.hpp"
#include "url.hpp"

typedef boost::shared_ptr <AsyncFile> AsyncFilePtr;

WebUIClient::WebUIClient():
	socket_(System::GetIo()), 
	request_(REQUEST_SIZE), 
	uploader_(System::GetIo(), socket_)
{
}

ip::Endpoint WebUIClient::GetEndpoint()
{
	ip::Endpoint ep(socket_.remote_endpoint().address().to_v4().to_ulong(), socket_.remote_endpoint().port());
	ep.address.Reverse();
	return ep;
}

void WebUIClient::Start()
{
	ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
}

void WebUIClient::OnHeader(const bs::error_code& err)
{
	if(!err)
	{
		contentLength_ = 0;
		std::istream r(&request_);
		std::string reqType, reqProto;
		fileOffset_ = 0;
		fileLength_ = 0;
		if(r >> reqType >> object_ >> reqProto)
		{
			std::string line;
			r.ignore(1);
			while(getline(r, line) && line != "\r")
			{
				std::stringstream s(line);
				std::string field;
				s >> field;
				if(boost::iequals(field, "Connection:"))
				{
					boost::to_lower(line);
					keepAlive_ = line.find("keep-alive") != std::string::npos ? System::Now() : 0;
				}
				if(boost::iequals(field, "content-length:"))
				{
					s >> contentLength_;
				}
			}

			if(contentLength_ > REQUEST_SIZE) DetachMe();
			else OnContent(err);
		}
		else DetachMe();
	}
	else 
	{
		DetachMe();
	}
}

void WebUIClient::DetachMe()
{
	System::GetWebUi()->Detach(shared_from_this());
}

void WebUIClient::OnContent(const bs::error_code& err)
{
	if(!err && contentLength_ >= request_.size())
	{
		contentLength_ -= request_.size();
		std::istream r(&request_);
		std::copy(std::istreambuf_iterator<char>(r), std::istreambuf_iterator<char>(), std::back_inserter(content_));
		if(contentLength_ > 0)
			ba::async_read(socket_, request_, ba::transfer_at_least(1), 
				boost::bind(&WebUIClient::OnContent, this, ba::placeholders::error));
		else
			OnRequest();

	}
	else DetachMe();
}

void WebUIClient::OnRequest()
{
	System::LogAdv() << "WebUI request: " << object_ << std::endl;

	try
	{
		if(boost::starts_with(object_, "/img"))
		{
			object_.insert(0, System::Home() + "/webui/default");
			ServeFile();
		}
		else
			HandleCommand();

	}
	catch(std::exception& e)
	{
		System::LogBas() << "WebUI error: " << e.what() << std::endl;
	}
}

void WebUIClient::ServeFile()
{
	std::ostream r(&response_);

	bool good = false;
	if(object_.find("..") != std::string::npos)
		r << "404 Not Found\r\n";
	else
	{
		if(FileSystem::Exists(object_))
		{
			r << "HTTP/1.1 200 OK\r\n";
			const std::string ext = FileSystem::Extension(object_);
			if(boost::iequals(ext, ".png"))
				r << "Content-Type: image/png\r\n";
			else if(boost::iequals(ext, ".css"))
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
		keepAlive_ = System::Now() + ALIVE_TIME;
	}

	r << "\r\n";
	
	if(good)
		ba::async_write(socket_, response_, boost::bind(&WebUIClient::FileHeaderSent, this, ba::placeholders::error));
	else
		ba::async_write(socket_, response_, boost::bind(&WebUIClient::TransferComplete, this, ba::placeholders::error));
}

void WebUIClient::FileHeaderSent(const bs::error_code& err)
{
	if(!err)
	{
		AsyncFilePtr pFile = AsyncFilePtr(new AsyncFile);
		pFile->Open(object_, fio::read);
		if(pFile->Opened())
		{
			uploader_.Init(pFile, fileOffset_, fileLength_);
			uploader_.Send(boost::bind(&WebUIClient::TransferComplete, this, ba::placeholders::error));
		}
		else
		{
			DetachMe();
		}
	}
	else
		DetachMe();
}

void WebUIClient::HandleCommand()
{
	if(content_.size() > 0)
	{
		object_.push_back('&');
		std::copy(content_.begin(), content_.end(), std::back_inserter(object_));
	}

	if(!object_.empty())
		object_.erase(0, 1);

	if(object_.empty()) 
		object_ = StaticName::ToString(Ui::Tags::home);

	Ui::Command cmd;
	
	std::string::size_type cmdSepPos = object_.find('?');
	if(cmdSepPos != std::string::npos)
		object_[cmdSepPos] = '&';

	cmd.FromString(url::Decode(object_), '&');

	const std::string root = System::GetWebUi()->GetStyleRoot();
	if(root.empty())
	{
		System::LogBas() << "WARNING: Couldn't find style folder. Please set valid style name in sharelin.conf" << std::endl;
		std::ostream r(&response_);
		r << "HTTP/1.1 500 Internal server error\r\n\r\n";
		ba::async_write(socket_, response_, boost::bind(&WebUIClient::PageHeaderSent, this, ba::placeholders::error));
		return;
	}

	std::string result;
	WebuiControl cnt(cmd, result);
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
		keepAlive_ = System::Now() + ALIVE_TIME;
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
		System::GetWebUi()->Detach(shared_from_this());
}


void WebUIClient::TransferComplete(const bs::error_code& err)
{
	if(!err && keepAlive_ >= System::Now())
	{
		ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
	}
	else
	{
		System::GetWebUi()->Detach(shared_from_this());
	}
}

