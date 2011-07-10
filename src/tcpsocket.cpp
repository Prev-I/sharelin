/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#include "tcpsocket.hpp"

TcpSocket::SocketType& TcpSocket::Socket()
{
	if(!Created()) throw NotCreated();

	return *pSocket_;
}

void TcpSocket::Create()
{
	if(Created()) throw AlreadyCreated();

}

void TcpSocket::Assign(TcpSocket& s)
{
	if(Created()) Close();

	pSocket_ = s.pSocket_;

	s.pSocket_ = 0;
}

void TcpSocket::Close()
{
	if(!Created()) throw NotCreated();

	pSocket_->close();

	delete pSocket_;
	pSocket_ = 0;
}

TcpSocket::~TcpSocket()
{
	if(Created()) Close();
}

