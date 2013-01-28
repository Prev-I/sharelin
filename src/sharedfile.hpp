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

#ifndef SHAREDFILE_HPP
#define SHAREDFILE_HPP

#include <stdexcept>

#include <boost/weak_ptr.hpp>

#include "file.hpp"

class SharedFile
{
public:
	typedef boost::shared_ptr<File> FilePtr;

	struct LockFailed: public std::logic_error
	{
		LockFailed(): std::logic_error("Couldn't lock file info") {}
	};

	SharedFile(): opened_(false) {}
	SharedFile(FilePtr p): file_(p), opened_(false) {}
	SharedFile(const SharedFile&);
	SharedFile& operator=(const SharedFile&);
	~SharedFile();

	void open();
	void close();
	void create();

	bool expired() const { return file_.expired(); }
	operator bool() const { return !expired(); };
	void read(char*, int64, int64);
	void write(const char*, int64, int64);
	void shutdown();

	const FileInfo& info() const { return lock()->info(); }
	file_offset_t size() const { return info().size; }
	std::string path() const { return info().path; }
	std::string title() const { return info().title(); }
	void requested() { lock()->requested(); }
	void hit() { lock()->hit(); }
	Id partial() const { return info().partial; }
	void partial(Id id) { lock()->partial(id); }
	hash::SHA1 sha1() const { return info().sha1; }
	hash::TTR ttr() const { return info().ttr; }
	hash::MD5 md5() const { return info().md5; }
	hash::ED2K ed2k() const { return info().ed2k; }
	std::string name() const { return info().name; }
	void name(const std::string& s) { lock()->name(s); }
	void sha1(const hash::SHA1&);
	void ttr(const hash::TTR&);
	void md5(const hash::MD5&);
	void ed2k(const hash::ED2K&);
	void resolve_hashes(const hash::SHA1& hsha1, const hash::TTR& httr, const hash::MD5& hmd5, const hash::ED2K& hed2k) { lock()->resolve_hashes(hsha1, httr, hmd5, hed2k); }
	const FileMap& map() const { return info().map; }
	void tiger_tree(const TigerTree& t) { lock()->tiger_tree(t); }
	const TigerTree tiger_tree() const { return info().tiger_tree; }
	void release();
	void sync() { lock()->sync(); }
	void set_valid(ByteRange r) { lock()->set_valid(r); }
	void set_invalid(ByteRange r) { lock()->set_invalid(r); }
	void relink(const std::string&);
	void finalize_partial(const std::string& f) { lock()->finalize_partial(f); }

	//const File* operator->() const { return lock().get(); }
	//const File& operator*() const { return *lock().get(); }


protected:
	FilePtr lock() const
	{
		if (!file_.lock()) throw LockFailed();

		return file_.lock();
	}

	boost::weak_ptr<File> file_;
	bool opened_;
};

#endif //SHAREDFILE_HPP
