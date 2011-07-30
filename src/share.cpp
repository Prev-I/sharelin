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

#include "share.hpp"
#include "sharemanager.hpp"

Share::Share():
	manager_(new ShareManager)
{
}

Share::~Share()
{
}

void Share::shutdown()
{
	manager_->shutdown();
}

void Share::start()
{
	manager_->start();
}

void Share::tick()
{
	manager_->tick();
}

WeakFileInfo Share::add(const FileInfo& f)
{
	return manager_->Add(f);
}

void Share::update(const FileInfo& f)
{
	manager_->update(f);
}

void Share::sync()
{
	manager_->RequestSync();
}

void Share::dump(Container& c)
{
	manager_->Dump(std::back_inserter(c));
}

WeakFileInfo Share::findPath(const std::string& path)
{
	return manager_->find(path);
}

WeakFileInfo Share::findId(ID id)
{
	return manager_->find(id);
}

WeakFileInfo Share::findHash(const Hashes::SHA1& h)
{
	return manager_->find(h);
}

WeakFileInfo Share::findHash(const Hashes::TTR& h)
{
	return manager_->find(h);
}

WeakFileInfo Share::findHash(const Hashes::MD5& h)
{
	return manager_->find(h);
}

WeakFileInfo Share::findHash(const Hashes::ED2K& h)
{
	return manager_->find(h);
}

void Share::remove(WeakFileInfo i)
{
	manager_->Remove(i->id);
}

void Share::rename(const std::string& from, const std::string& to)
{
	manager_->Rename(from, to);
}

WeakFileInfo Share::findUrn(const std::string& urn)
{
	return manager_->GetByUrn(urn);
}

void Share::requested(WeakFileInfo i)
{
	manager_->requested(i);
}

void Share::hit(WeakFileInfo i)
{
	manager_->hit(i);
}

WeakFileInfo Share::findHashes(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::ED2K& ed2k, Hashes::MD5& md5)
{
	return manager_->GetByHashes(sha1, ttr, ed2k, md5);
}

void Share::findDn(const std::string& dn, Container& c)
{
	manager_->FindByDn(dn, std::back_inserter(c));
}

const QueryHashTable& Share::qht()
{
	return manager_->Qht();
}

std::time_t Share::qhtTime()
{
	return manager_->QhtTime();
}



