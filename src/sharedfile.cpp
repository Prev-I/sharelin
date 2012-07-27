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

#include "sharedfile.hpp"

SharedFile::SharedFile(const SharedFile& f): opened_(false)
{
	file_ = f.file_;
	if(f.opened_) open();
}

SharedFile& SharedFile::operator=(const SharedFile& f)
{
	if(&f != this)
	{
		close();

		file_ = f.file_;
		if(f.opened_) open();
	}

	return *this;
}

void SharedFile::shutdown()
{
	lock()->shutdown();
}

void SharedFile::relink(const std::string& s)
{
	lock()->relink(s);
}

void SharedFile::release()
{
	close();
	file_.reset();
}

void SharedFile::read(char* buffer, int64 length, int64 offset)
{
	lock()->read(buffer, length, offset);
}

void SharedFile::write(const char* buffer, int64 length, int64 offset)
{
	lock()->write(buffer, length, offset);
}

void SharedFile::sha1(const Hashes::SHA1& h) { lock()->sha1(h); }
void SharedFile::ttr(const Hashes::TTR& h) { lock()->ttr(h); }
void SharedFile::md5(const Hashes::MD5& h) { lock()->md5(h); }
void SharedFile::ed2k(const Hashes::ED2K& h) { lock()->ed2k(h); }

void SharedFile::open()
{
	if(!opened_)
		lock()->open();
	opened_ = true;
}

void SharedFile::close()
{
	if(opened_)
	{
		if(file_.lock()) file_.lock()->close();
		opened_ = false;
	}
}

void SharedFile::create()
{
	lock()->create();
}

SharedFile::~SharedFile()
{
	if(opened_) close();
}

