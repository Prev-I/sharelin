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

#include "share_mgr.hpp"
#include "share/manager.hpp"
#include "share/localqht.hpp"
#include "share/storage.hpp"
#include "share/hasher.hpp"
#include "querylang.hpp"
#include "app.hpp"
#include "share/tag.hpp"

using boost::istarts_with;
using namespace share;

ShareMgr::ShareMgr():
	impl_(new share::Manager)
{
}

ShareMgr::~ShareMgr()
{
	delete impl_;
}

void ShareMgr::shutdown()
{
	impl_->shutdown();
}

void ShareMgr::start()
{
	impl_->start();
}

void ShareMgr::tick()
{
	impl_->tick();
}

void ShareMgr::updateSettings()
{
	impl_->updateSettings();
}

share::WeakInfo ShareMgr::add(const share::FileInfo& f)
{
	share::WeakInfo w = impl_->storage().add(f);
	impl_->qht().update(*w);
	return w;
}

void ShareMgr::update(const share::FileInfo& f)
{
	impl_->storage().update(f);
	impl_->qht().update(f);
}

void ShareMgr::dump(share::Container& c)
{
	impl_->storage().dump(std::back_inserter(c));
}

share::WeakInfo ShareMgr::findPath(const std::string& path)
{
	return impl_->storage().find<tag::path>(path);
}

share::WeakInfo ShareMgr::findId(Id id)
{
	return impl_->storage().find<tag::id>(id);
}

share::WeakInfo ShareMgr::findHash(const Hashes::SHA1& h)
{
	return impl_->storage().find<tag::sha1>(h);
}

share::WeakInfo ShareMgr::findHash(const Hashes::TTR& h)
{
	return impl_->storage().find<tag::ttr>(h);
}

share::WeakInfo ShareMgr::findHash(const Hashes::MD5& h)
{
	return impl_->storage().find<tag::md5>(h);
}

share::WeakInfo ShareMgr::findHash(const Hashes::ED2K& h)
{
	return impl_->storage().find<tag::ed2k>(h);
}

void ShareMgr::remove(share::WeakInfo w)
{
	impl_->storage().remove(w);
}

void ShareMgr::remove(const std::string& path)
{
	remove(findPath(path));
}

void ShareMgr::finalize(share::WeakInfo w, const std::string& path)
{
	impl_->storage().rename(w, path);
	impl_->storage().finalize(w);
}

share::WeakInfo ShareMgr::findUrn(const std::string& urn)
{
	const std::size_t pos = urn.find_last_of( ':' );
	if( pos == std::string::npos ) return share::WeakInfo();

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

	return share::WeakInfo();
}

void ShareMgr::requested(share::WeakInfo i)
{
	impl_->storage().requested(i);
}

void ShareMgr::hit(share::WeakInfo i)
{
	impl_->storage().hit(i);
}

share::WeakInfo ShareMgr::findHashes(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::ED2K& ed2k, Hashes::MD5& md5)
{
	share::WeakInfo p;

	if (!p && !sha1.empty()) p = findHash(sha1);
	if (!p && !ttr.empty()) p = findHash(ttr);
	if (!p && !md5.empty()) p = findHash(md5);
	if (!p && !ed2k.empty()) p = findHash(ed2k);

	return p;
}

void ShareMgr::findDn(const std::string& dn, share::Container& c, std::size_t maxResults)
{
	std::set<std::string> include;
	std::set<std::string> exclude;

	G2::KeywordsFromQuery(dn, std::inserter(include, include.begin()), std::inserter(exclude, exclude.begin()));

	impl_->storage().findDn(include.begin(), include.end(), exclude.begin(), exclude.end(), std::back_inserter(c), maxResults);
}

const share::QueryHashTable& ShareMgr::qht()
{
	return impl_->qht().get();
}

std::time_t ShareMgr::qhtTime()
{
	return impl_->qht().timestamp();
}

