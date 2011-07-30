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

#include "interface.hpp"
#include "manager.hpp"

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

WeakInfo Interface::add(const FileInfo& f)
{
	return manager_->Add(f);
}

void Interface::update(const FileInfo& f)
{
	manager_->update(f);
}

void Interface::sync()
{
	manager_->RequestSync();
}

void Interface::dump(Container& c)
{
	manager_->Dump(std::back_inserter(c));
}

WeakInfo Interface::findPath(const std::string& path)
{
	return manager_->find(path);
}

WeakInfo Interface::findId(ID id)
{
	return manager_->find(id);
}

WeakInfo Interface::findHash(const Hashes::SHA1& h)
{
	return manager_->find(h);
}

WeakInfo Interface::findHash(const Hashes::TTR& h)
{
	return manager_->find(h);
}

WeakInfo Interface::findHash(const Hashes::MD5& h)
{
	return manager_->find(h);
}

WeakInfo Interface::findHash(const Hashes::ED2K& h)
{
	return manager_->find(h);
}

void Interface::remove(WeakInfo i)
{
	manager_->Remove(i->id);
}

void Interface::rename(const std::string& from, const std::string& to)
{
	manager_->Rename(from, to);
}

WeakInfo Interface::findUrn(const std::string& urn)
{
	return manager_->GetByUrn(urn);
}

void Interface::requested(WeakInfo i)
{
	manager_->requested(i);
}

void Interface::hit(WeakInfo i)
{
	manager_->hit(i);
}

WeakInfo Interface::findHashes(const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::ED2K& ed2k, Hashes::MD5& md5)
{
	return manager_->GetByHashes(sha1, ttr, ed2k, md5);
}

void Interface::findDn(const std::string& dn, Container& c)
{
	manager_->FindByDn(dn, std::back_inserter(c));
}

const QueryHashTable& Interface::qht()
{
	return manager_->Qht();
}

std::time_t Interface::qhtTime()
{
	return manager_->QhtTime();
}

} //namespace share


