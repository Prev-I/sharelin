/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2012 Andrey Stroganov <savthe@gmail.com>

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

#ifndef NET_ERR_HPP
#define NET_ERR_HPP

#include <boost/system/error_code.hpp>

namespace net_err
{
	enum net_err_t
	{
		bad_reply,
		queued,
		forced_range,
		busy,
		denied
	};

	class ErrorCategory: public boost::system::error_category
	{
	public:
		const char* name() const { return "Network error category"; }
		std::string message(int e) const
		{
			switch(e)
			{
				case bad_reply: return "Bad reply";
				case queued: return "Queued";
				case forced_range: return "Host is forcing the range which was not requested";
				case busy: return "Host is busy";
				case denied: return "Request was denied";
			}

			return "unknown error code";
		}
	};

	ErrorCategory& category();
};

#endif // NET_ERR_HPP

