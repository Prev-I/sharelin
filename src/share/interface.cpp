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

#include <boost/algorithm/string.hpp>

#include "interface.hpp"
#include "manager.hpp"
#include "localqht.hpp"
#include "storage.hpp"
#include "hasher.hpp"
#include "syncer.hpp"
#include "../querylang.hpp"
#include "../app.hpp"
#include "debug.hpp"

using boost::istarts_with;

namespace share {

Interface::Interface():
	manager_(new Manager)
{
}

Interface::~Interface()
{
}

void Interface::shutdown()
{
	manager_->shutdown();
}

void Interface::start()
{
	manager_->start();
}

void Interface::tick()
{
	manager_->tick();
}

void Interface::updateSettings()
{
	manager_->updateSettings();
}

WeakInfo Interface::add(const FileInfo& f)
{
	WeakInfo w = manager_->storage().add(f);
	manager_->qht().update(*w);
	return w;
}

void Interface::update(const FileInfo& f)
{
	manager_->storage().update(f);
	manager_->qht().update(f);
}

void Interface::sync()
{
	manager_->RequestSync();
}

void Interface::dump(Container& c)
{
	manager_->storage().dump(std::back_inserter(c));
}

WeakInfo Interface::findPath(const std::string& path)
{
	return manager_->storage().find<tag::path>(path);
}

WeakInfo Interface::findId(Id id)
{
	return manager_->storage().find<tag::id>(id);
}

WeakInfo Interface::findHash(const Hashes::SHA1& h)
{
	return manager_->storage().find<tag::sha1>(h);
}

WeakInfo Interface::findHash(const Hashes::TTR& h)
{
	return manager_->storage().find<tag::ttr>(h);
}

WeakInfo Interface::findHash(const Hashes::MD5& h)
{
	return manager_->storage().find<tag::md5>(h);
}

WeakInfo Interface::findHash(const Hashes::ED2K& h)
{
	return manager_->storage().find<tag::ed2k>(h);
}

void Interface::remove(WeakInfo w)
{
	manager_->storage().remove(w);
}

void Interface::remove(const std::string& path)
{
	remove(findPath(path));
}

void Interface::finalize(WeakInfo w, const std::string& path)
{
	manager_->storage().rename(w, path);
	manager_->storage().finalize(w);
}

WeakInfo Interface::findUrn(const std::string& urn)
{
	const std::size_t pos = urn.find_last_of( ':' );
	if( pos == std::string::npos ) return WeakInfo();

	try
	{
		if( istarts_with( urn, "urn:sha1:" ) || istarts_with( urn, "sha1:" ) )
			return findHash( Hashes::SHA1( urn.substr( pos + 1 ) ) );

		if( istarts_with( urn, "urn:ttr:" ) || istarts_with( urn, "ttr:" ) )
			return findHash( Hashes::TTR( urn.substr( pos + 1 ) ) );

		if( istarts_with( urn, "urn:ed2k:" ) || istarts_with( urn, "ed2k:" ) )
			return findHash( Hashes::ED2K( urn.substr( pos + 1 ) ) );

		if( istarts_with( urn, "urn:md5:" ) || istarts_with( urn, "md5:" ) )
			return findHash( Hashes::MD5( urn.substr( pos + 1 ) ) );
	}
	catch(std::exception&){}

	return WeakInfo();
}

void Interface::requested(WeakInfo i)
{
	manager_->storage().requested(i);
}

void Interface::hit(WeakInfo i)
{
	manager_->storage().hit(i);
}

WeakInfo Interface::findHashes(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::ED2K& ed2k, Hashes::MD5& md5)
{
	WeakInfo p;

	if (!p && !sha1.empty()) p = findHash(sha1);
	if (!p && !ttr.empty()) p = findHash(ttr);
	if (!p && !md5.empty()) p = findHash(md5);
	if (!p && !ed2k.empty()) p = findHash(ed2k);

	return p;
}

void Interface::findDn(const std::string& dn, Container& c, std::size_t maxResults)
{
	std::set<std::string> include;
	std::set<std::string> exclude;

	G2::KeywordsFromQuery(dn, std::inserter(include, include.begin()), std::inserter(exclude, exclude.begin()));

	manager_->storage().findDn(include.begin(), include.end(), exclude.begin(), exclude.end(), std::back_inserter(c), maxResults);
}

const QueryHashTable& Interface::qht()
{
	return manager_->qht().get();
}

std::time_t Interface::qhtTime()
{
	return manager_->qht().timestamp();
}

} //namespace share


