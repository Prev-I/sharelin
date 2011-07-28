/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010 by Andrew Stroganov <savthe@gmail.com>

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

#ifndef SHARECACHE_HPP
#define SHARECACHE_HPP

#include <string>

#include <boost/multi_index_container.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/weak_ptr.hpp>

#include "hashes.hpp"
#include "types.hpp"
#include "fileinfo.hpp"

class ShareCache
{
public:
	struct tagPath{};
	struct tagSha1{};
	struct tagMd5{};
	struct tagEd2k{};
	struct tagTtr{};
	struct tagId{};
	struct tagPtr{};

private:
	struct CachedInfo
	{
		CachedInfo(FileInfoPtr p): path(p->path), sha1(p->sha1), ttr(p->ttr),
			ed2k(p->ed2k), md5(p->md5), id(p->id), ptr(p) {}

		std::string path;
		Hashes::SHA1 sha1;
		Hashes::TTR ttr;
		Hashes::ED2K ed2k;
		Hashes::MD5 md5;
		ID id;
		FileInfoPtr ptr;
	};

	typedef boost::multi_index_container<
		CachedInfo, boost::multi_index::indexed_by<
			boost::multi_index::ordered_unique< boost::multi_index::tag<tagPath>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, std::string, path)>,
			boost::multi_index::ordered_unique< boost::multi_index::tag<tagId>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, ID, id)>,
			boost::multi_index::ordered_unique< boost::multi_index::tag<tagPtr>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, FileInfoPtr, ptr)>,
			boost::multi_index::ordered_non_unique< boost::multi_index::tag<tagSha1>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, Hashes::SHA1, sha1)>,
			boost::multi_index::ordered_non_unique< boost::multi_index::tag<tagMd5>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, Hashes::MD5, md5)>,
			boost::multi_index::ordered_non_unique< boost::multi_index::tag<tagEd2k>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, Hashes::ED2K, ed2k)>,
			boost::multi_index::ordered_non_unique< boost::multi_index::tag<tagTtr>, BOOST_MULTI_INDEX_MEMBER(CachedInfo, Hashes::TTR, ttr)>
		> 
	> InfoContainer;

public:
	struct NotFound: public std::runtime_error
	{
		NotFound(): std::runtime_error("Object not found") {}
	};

	struct AlreadyShared: public std::runtime_error
	{
		AlreadyShared(): std::runtime_error("Object is already shared") {}
	};

	void add(FileInfoPtr);
	void update(FileInfoPtr);
	void remove(FileInfoPtr);

	bool empty() const { return cache_.empty(); }
	std::size_t size() const { return cache_.size(); }

	template <typename tag, typename Key>
	FileInfoPtr get(Key key) const { return getIterator<tag>(key)->ptr; }

	template <typename T>
	void dump(T begin) const
	{
		for(InfoContainer::iterator i = cache_.begin(); i != cache_.end(); ++i)
			*begin++ = i->ptr;
	}

private:

	template <typename tag, typename Key> 
	typename InfoContainer::index_iterator<tag>::type getIterator(Key key) const
	{
		typename InfoContainer::index_iterator<tag>::type i = cache_.get<tag>().find(key);
		if(i != cache_.get<tag>().end()) 
			return i;
		throw NotFound();
	}

	InfoContainer cache_;
};

#endif //SHARECACHE_HPP
