/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov <savthe@gmail.com>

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

#ifndef SHARE_MGR_HPP
#define SHARE_MGR_HPP

#include <boost/noncopyable.hpp>

#include "share/weakinfo.hpp"
#include "share/queryhashtable.hpp"
#include "share/container.hpp"

namespace share { class Manager; }

class ShareMgr: public boost::noncopyable
{
public:
	ShareMgr();
	~ShareMgr();

	void shutdown();
	void start();
	void tick();
	void updateSettings();
	share::WeakInfo add(const share::FileInfo&);
	void update(const share::FileInfo&);
	void dump(share::Container&);
	void remove(share::WeakInfo);
	void remove(const std::string&);
	void finalize(share::WeakInfo, const std::string&);
	void requested(share::WeakInfo);
	void hit(share::WeakInfo);

	share::WeakInfo findPath(const std::string& path);
	share::WeakInfo findUrn(const std::string&);
	share::WeakInfo findId(Id);
	share::WeakInfo findHash(const Hashes::SHA1&);
	share::WeakInfo findHash(const Hashes::TTR&);
	share::WeakInfo findHash(const Hashes::MD5&);
	share::WeakInfo findHash(const Hashes::ED2K&);
	share::WeakInfo findHashes(const Hashes::SHA1&, const Hashes::TTR&, const Hashes::ED2K&, Hashes::MD5&);
	void findDn(const std::string&, share::Container&, std::size_t maxResults = 0);

	const share::QueryHashTable& qht();
	std::time_t qhtTime();

private:
	share::Manager* impl_;
};

#endif //SHARE_MGR_HPP

