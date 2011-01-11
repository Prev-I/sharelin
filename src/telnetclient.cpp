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

#include <algorithm>

#include <boost/algorithm/string.hpp>

#include "telnetclient.hpp"
#include "telnetserver.hpp"
#include "uiserver.hpp"
#include "settings.hpp"
#include "ui/query.hpp"
//#include "uicontrol.hpp"
#include "ui/template.hpp"
#include "system.hpp"
#include "ipsegment.hpp"
#include "foreach.hpp"
#include "identity.hpp"
#include "telnettools.hpp"

using boost::iequals; 
using boost::trim;
using TelnetTools::FormatAscii;

TelnetClient::TelnetClient(TelnetServer* pServer):
	socket_(System::GetIo()), 
	message_(64 * 1024),
	closed_(false),
	pServer_(pServer)
{
}

std::string TelnetClient::GetPromt() const
{
	Ui::Template t;
	std::string promt = std::string(Ident::name) + ": ";
	t.Load(pServer_->StyleRoot() + "/promt.tpl");
	t.Format(promt);
	FormatAscii(promt);

	return promt;
}

Ip::Endpoint TelnetClient::GetEndpoint()
{
	Ip::Endpoint e(socket_.remote_endpoint().address().to_v4().to_ulong(), socket_.remote_endpoint().port());
	e.address.Reverse();
	return e;
}

void TelnetClient::Start()
{
	const Ip::Address addr = GetEndpoint().address;

	bool found = false;
	foreach(IpSegment s, System::GetSettings()->general.uisegments)
		found |= s.Contains(addr);

	if(!found)
	{
		std::ostream r(&message_);
		r << "IP not allowed" << "\r\n";
		ba::async_write(socket_, message_, 
				boost::bind(&TelnetClient::OnFinal, shared_from_this(), ba::placeholders::error));
	}
	else 
	{
		reply_ += GetPromt();
		ba::async_write(socket_, ba::buffer(reply_), boost::bind(&TelnetClient::OnReplySent, shared_from_this(), ba::placeholders::error));
	}
	//	ba::async_read_until(socket_, message_, "\r\n", 
	//		boost::bind(&TelnetClient::OnData, shared_from_this(), ba::placeholders::error));
}

void TelnetClient::OnData(const bs::error_code& err)
{
	if(closed_) return;

	if(!err)
	{
		std::istream r(&message_);
		std::string line;
		std::getline(r, line);
		trim(line);
		System::LogBas() << "Got telnet query from " << GetEndpoint() << " => " << line << std::endl;
		if(iequals(line, "exit") || iequals(line, "\x04"))
		{
			DetachMe();
			return;
		}
		else ProcessQuery(line);

	}
	else if(err != ba::error::operation_aborted)
	{
		System::LogBas() << "Telnet client " << GetEndpoint() << " => " << err.message() << std::endl;
		DetachMe();
		return;
	}

}

void TelnetClient::OnReplySent(const bs::error_code& err)
{
	if(closed_) return;
	if(!err) ba::async_read_until(socket_, message_, "\r\n", boost::bind(&TelnetClient::OnData, shared_from_this(), ba::placeholders::error));
	else if(err != ba::error::operation_aborted)
	{
		System::LogBas() << "Telnet client " << GetEndpoint() << " => " << err.message() << std::endl;
		DetachMe();
		return;
	}
}

void TelnetClient::Close()
{
	if(!closed_)
	{
		if(socket_.is_open()) socket_.close();
		closed_ = true;
	}
}

void TelnetClient::DetachMe()
{
	boost::shared_ptr<TelnetClient> me(shared_from_this());
	Close();
	System::GetTelnet()->Detach(me);
}

void TelnetClient::ProcessQuery(const std::string& sq)
{
	//cmd.FromString(scmd_, ' ');

	Ui::Query query;
	std::string result;

	try 
	{ 
		query.FromString(sq, ' ');
		pServer_->ProcessQuery(query, result);
		//const std::string root = System::GetTelnet()->GetStyleRoot();
		//if(root.empty()) throw std::runtime_error("Couldn't find telnet style folder. Please set valid style name in sharelin.conf");
		//cmd.FromString(scmd, ' '); 
	//	UiControl cnt(root, System::GetWebui()->GetPrefs());
	//	cnt.Run(cmd, result);
	}
	catch(std::exception& e)
	{
		System::LogBas() << "Telnet query error: " << sq << " => " << e.what() << std::endl;
		result = std::string("Query error: ") + std::string(e.what());
	}

	//UiControl cnt(cmd, result);
	FormatAscii(result);
	result += "\r\n" + GetPromt();
	reply_.clear();
	reply_.reserve(result.size());
	std::copy(result.begin(), result.end(), std::back_inserter(reply_));

	ba::async_write(socket_, ba::buffer(reply_), boost::bind(&TelnetClient::OnReplySent, shared_from_this(), ba::placeholders::error));
}

void TelnetClient::OnFinal(const bs::error_code& err)
{
	if(closed_) return;

	if(err != ba::error::operation_aborted)
		DetachMe();
}

