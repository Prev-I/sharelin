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

#ifndef SHARE_HPP
#define SHARE_HPP

#include <vector>
#include <memory>

#include "weakfileinfo.hpp"
#include "queryhashtable.hpp"

class ShareManager;

class Share
{
public:
	typedef std::vector <WeakFileInfo> Container;

	Share();
	~Share();
	void shutdown();
	void start();
	void tick();
	WeakFileInfo add(const FileInfo&);
	void update(const FileInfo&);
	void sync();
	void dump(Container&);
	void remove(WeakFileInfo);
	void rename(const std::string& from, const std::string& to);
	void requested(WeakFileInfo);
	void hit(WeakFileInfo);

	WeakFileInfo findPath(const std::string& path);
	WeakFileInfo findUrn(const std::string&);
	WeakFileInfo findId(ID);
	WeakFileInfo findHash(const Hashes::SHA1&);
	WeakFileInfo findHash(const Hashes::TTR&);
	WeakFileInfo findHash(const Hashes::MD5&);
	WeakFileInfo findHash(const Hashes::ED2K&);
	WeakFileInfo findHashes(const Hashes::SHA1&, const Hashes::TTR&, const Hashes::ED2K&, Hashes::MD5&);
	void findDn(const std::string&, Container&);

	const QueryHashTable& qht();
	std::time_t qhtTime();

private:
	std::auto_ptr<ShareManager> manager_;
};

#endif //SHARE_HPP

