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
	Interface();
	~Interface();

	void shutdown();
	void start();
	void tick();
	void updateSettings();
	void sync();
	void dump(Container&);
	void remove(Id);
//	void finalize(WeakInfo, const std::string&);
	void requested(Id);
	void hit(Id);

	FileMetadata findPath(const std::string& path);
	FileMetadata findUrn(const std::string&);
	FileMetadata find_id(Id);
	FileMetadata findHash(const Hashes::SHA1&);
	FileMetadata findHash(const Hashes::TTR&);
	FileMetadata findHash(const Hashes::MD5&);
	FileMetadata findHash(const Hashes::ED2K&);
	FileMetadata findHashes(const Hashes::SHA1&, const Hashes::TTR&, const Hashes::ED2K&, Hashes::MD5&);
	void findDn(const std::string&, Container&, std::size_t maxResults = 0);

	const QueryHashTable& qht();
	std::time_t qhtTime();

private:
	std::auto_ptr<Manager> manager_;
};

} //namespace share

#endif //SHARE_INTERFACE_HPP

