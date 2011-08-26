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

#ifndef SHARE_INTERFACE_HPP
#define SHARE_INTERFACE_HPP

#include <vector>
#include <memory>

#include <boost/noncopyable.hpp>

#include "weakinfo.hpp"
#include "queryhashtable.hpp"
#include "container.hpp"

namespace share {

class Manager;
class Storage;
class LocalQht;
class Hasher;
class Syncer;

class Interface: public boost::noncopyable
{
public:
	static Interface& instance();

	~Interface();

	void shutdown();
	void start();
	void tick();
	void updateSettings();
	WeakInfo add(const FileInfo&);
	void update(const FileInfo&);
	void sync();
	void dump(Container&);
	void remove(WeakInfo);
	void rename(const std::string& from, const std::string& to);
	void requested(WeakInfo);
	void hit(WeakInfo);

	WeakInfo findPath(const std::string& path);
	WeakInfo findUrn(const std::string&);
	WeakInfo findId(Id);
	WeakInfo findHash(const Hashes::SHA1&);
	WeakInfo findHash(const Hashes::TTR&);
	WeakInfo findHash(const Hashes::MD5&);
	WeakInfo findHash(const Hashes::ED2K&);
	WeakInfo findHashes(const Hashes::SHA1&, const Hashes::TTR&, const Hashes::ED2K&, Hashes::MD5&);
	void findDn(const std::string&, Container&, std::size_t maxResults = 0);

	const QueryHashTable& qht();
	std::time_t qhtTime();

private:
	Interface();

	std::auto_ptr<Manager> manager_;
};

} //namespace share

#endif //SHARE_INTERFACE_HPP

