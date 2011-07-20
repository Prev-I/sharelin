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

#ifndef GATEKEEPER_HPP
#define GATEKEEPER_HPP

#include <string>

#include <boost/shared_ptr.hpp>
#include "boost/enable_shared_from_this.hpp"

#include "io.hpp"
#include "ip.hpp"

class Gatekeeper: public boost::enable_shared_from_this<Gatekeeper>
{
public:
	typedef boost::shared_ptr<Gatekeeper> Ptr;

	virtual void Push(Ip::Endpoint) = 0;
	virtual TcpSocket& Socket() = 0;
	virtual Ip::Endpoint GetEndpoint() const = 0;
	virtual void ReleaseSocket(TcpSocketPtr&) = 0;
	virtual void Start() = 0;
	virtual void Close() = 0; 
	virtual const std::string& Message() const = 0;
	virtual ~Gatekeeper() {}
};

#endif //GATEKEEPER_HPP
