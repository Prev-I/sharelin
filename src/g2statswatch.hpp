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

#ifndef G2STATSWATCH_HPP
#define G2STATSWATCH_HPP

#include "io.hpp"
#include "g2stats.hpp"
#include "httpant.hpp"
#include "period.hpp"

class G2StatsWatch
{
public:
	G2StatsWatch(ba::io_service&);
	void OnTimer();
	void Shutdown();
	G2::Statistics GetStats() const { return stats_; }
	static const char* Provider() { return "http://crawler.trillinux.org"; }

private:
	enum {PERIOD = 10 * 60};
	boost::shared_ptr<HttpAnt> pAnt_;
	void OnFinished(const HttpAnt::Error&);
	Time::Period periodFetch_;
	G2::Statistics stats_;


/*
	void OnResolved(const bs::error_code& err, ba::ip::tcp::resolver::iterator iEndpoint);
	void OnConnected(const bs::error_code& err, ba::ip::tcp::resolver::iterator iEndpoint);
	void OnMessageSent(const bs::error_code& err);
	void OnResponse(const bs::error_code& err, std::size_t);
	void OnFile(const bs::error_code& err);
	void OnFileReceived();
	void AddCache(const std::string& address);
	void AddCache(const WebCache& gwc);
	void SessionFailed();
	void OnData(const bs::error_code&, std::size_t);
	void HandleMessage();
	bool SelectGwc();

	ba::ip::tcp::socket socket_;
	ba::ip::tcp::resolver resolver_;
	*/
};

#endif //G2STATSWATCH_HPP
