/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include <iostream>
#include "sharedcache.h"
#include <set>
#include "queryhashtable.h"
#include "misc.h"

std::string FileInfo::Name() const
{
	int pos = fullname.find_last_of('/');
	if(pos == std::string::npos) return fullname;
	return fullname.substr(pos + 1);
}

void SharedCache::Show()
{
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) {
		std::cout << i->hashed << "   " << i->Name() << " " << i->size << " " << i->sha1.GetHex() << " " << i->md5.GetHex() << " " << i->ttr.GetHex() << " " << i->bp.GetHex()<< " " << i->ed2k.GetHex()<<std::endl;
	}
}

void SharedCache::GetFileNames(std::set<std::string>& filenames) 
{
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++)
		filenames.insert(i->fullname);

}

void SharedCache::Add(const std::string& file_name)
{
	FileInfo fi;
	fi.fullname = file_name;
	fi.hashed = 0;
	fi.size = 0;
	Add(fi);
}

SharedCache::SharedCache()
{
	kb_size = 0;
	files_count = 0;

}

bool operator<(const files_set::iterator& it1, const files_set::iterator& it2)
{
	return it1->fullname < it2->fullname;
}

void SharedCache::Add(FileInfo fi)
{
	//assert(fi.size > 0);
	files_set::index_iterator<key_fullname>::type i = cache.get<key_fullname>().find(fi.fullname);
	if( i != get<key_fullname>(cache).end() ) {
		RemoveByName(fi.fullname);
	}
	assert(cache.get<key_fullname>().find(fi.fullname) == get<key_fullname>(cache).end());
	std::pair<files_set::iterator, bool> it = cache.insert(fi);
	files_count++;
	if(fi.hashed) {
		std::set<std::string> keywords;
		ExtractKeywords(fi.Name(), keywords);
		for(std::set<std::string>::iterator i = keywords.begin(); i != keywords.end(); i++) {
			map_keywords[ToLower(*i)].insert(it.first);
		}
	
		kb_size += fi.size / 1024;
	}
}

uint32 SharedCache::Size() const 
{
	return kb_size;
}

int SharedCache::Files() const 
{
	return files_count;
}

bool SharedCache::GetToHash(std::string& filename)
{
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) {
		if(i->hashed + 7 * 24 * 60 * 60 < time(0)) {
			filename = i->fullname;
			RemoveByName(i->fullname);
			return true;
		}
	}
	return false;
}

bool SharedCache::FindByHash(const HashSHA1& sha1, FileInfo& fi) const
{
	files_set::index_iterator<key_sha1>::type i = cache.get<key_sha1>().find(sha1);
	if(i == get<key_sha1>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashMD5& md5, FileInfo& fi) const
{
	files_set::index_iterator<key_md5>::type i = cache.get<key_md5>().find(md5);
	if(i == get<key_md5>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashED2K& ed2k, FileInfo& fi) const
{
	files_set::index_iterator<key_ed2k>::type i = cache.get<key_ed2k>().find(ed2k);
	if(i == get<key_ed2k>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashTTR& ttr, FileInfo& fi) const
{
	files_set::index_iterator<key_ttr>::type i = cache.get<key_ttr>().find(ttr);
	if(i == get<key_ttr>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashBP& bp, FileInfo& fi) const
{
	files_set::index_iterator<key_bp>::type i = cache.get<key_bp>().find(bp);
	if(i == get<key_bp>(cache).end()) return false;
	fi = *i;
	return true;
}

void SharedCache::Find(const std::string& dn, std::vector<FileInfo>& results)
{
	if(dn.size() < 3) return;
	
	std::string::size_type begin = 0, end = 0;
	bool include;
	std::list <std::string> incl, excl, incl_exact, excl_exact;
	//std::cout << "Got dname: " << dn << std::endl;
	while(begin < dn.size()) {
		switch(dn[begin]){
			case '-': include = false; begin++; break;
			case '+': include = true; begin++; break;
			case ' ': begin++; continue;
			default: include = true;
		}
		if(begin >= dn.size()) break;
		if(dn[begin] == ' ') continue;
		
		char sep = ' ';
		bool exact = false;
		if(dn[begin] == '"') {
			sep = '"';
			begin++;
			exact = true;
		}
		if(begin >= dn.size()) break;
		
		end = dn.find(sep, begin);
		end = (end != std::string::npos ? end : dn.size());
		assert(begin < end);
	
		if(end - begin > 2) {
			const std::string range = dn.substr(begin, end - begin);
			//std::list <std::string>* p_lst = include ? &incl : &excl;
			//std::list <std::string>* p_exact = include ? &incl_exact : &excl_exact;
			if(include) {
				if(exact) {
					std::stringstream stream(range);
					std::string word;
					while(stream >> word) incl.push_back(word);
					incl_exact.push_back(range);
				}
				else incl.push_back(range);
			}
			else {
				if(exact) excl_exact.push_back(range);
				else excl.push_back(range);
			}
		}
		
		begin = end + 1;
	}
	
/*	std::cout << "incl: ";
	for(std::list<std::string>::iterator i = incl.begin(); i != incl.end(); i++) std::cout << *i << "_";
	std::cout << std::endl;
	std::cout << "excl: ";
	for(std::list<std::string>::iterator i = excl.begin(); i != excl.end(); i++) std::cout << *i << "_" ;
	std::cout << std::endl;
	std::cout << "incl_exact: ";
	for(std::list<std::string>::iterator i = incl_exact.begin(); i != incl_exact.end(); i++) std::cout << *i << "_" ;
	std::cout << std::endl;
	std::cout << "excl_exact: ";
	for(std::list<std::string>::iterator i = excl_exact.begin(); i != excl_exact.end(); i++) std::cout << *i << "_" ;
	std::cout << std::endl;
*/	
	if(incl.empty()) return;
	
	std::list<files_set::iterator> res_iterators;
	std::list<std::string>::iterator i = incl.begin();
	std::map<std::string, std::set<files_set::iterator> > ::iterator it_kw = map_keywords.find(*i);
	if(it_kw == map_keywords.end()) return;
	std::copy(it_kw->second.begin(), it_kw->second.end(), std::back_inserter(res_iterators));
	
	i++;
	
	for(; i != incl.end() && !res_iterators.empty(); i++) ApplyKeyword(res_iterators, *i, true);
	for(i = excl.begin(); i != excl.end() && !res_iterators.empty(); i++) ApplyKeyword(res_iterators, *i, false);
	for(i = incl_exact.begin(); i != incl_exact.end() && !res_iterators.empty(); i++) {
		for(std::list<files_set::iterator>::iterator it_res = res_iterators.begin(); it_res != res_iterators.end();) {
			if(ToLower((*it_res)->Name()).find(*i) == std::string::npos) it_res = res_iterators.erase(it_res);
			else it_res++;
		}
	}
	
	for(i = excl_exact.begin(); i != excl_exact.end() && !res_iterators.empty(); i++) {
		for(std::list<files_set::iterator>::iterator it_res = res_iterators.begin(); it_res != res_iterators.end();) {
			if(ToLower((*it_res)->Name()).find(*i) != std::string::npos) it_res = res_iterators.erase(it_res);
			else it_res++;
		}
	}
	
	for(std::list<files_set::iterator>::iterator r = res_iterators.begin(); r != res_iterators.end() && results.size() < 15; r++) 
		results.push_back(**r);//*(cache.get<key_id>().find(*r)));

	/*	
	std::set<files_set::iterator> kw_set = GetIterators(*i);
	
		
*/
	/*	
	
	std::set<std::string>::const_iterator i;
	std::map<std::string, std::set<files_set::iterator> >::iterator it_kw;
	std::set<files_set::iterator> result_ids;
	for(i = words.begin(); i != words.end(); i++) {
		it_kw = map_keywords.find(*i);
		if(it_kw == map_keywords.end()) {
			result_ids.clear();
			return;
		}
		
		if(i == words.begin()) {
			result_ids = it_kw->second;
			continue;
		}
		
		std::set<files_set::iterator> tmpset;
		std::set_intersection(it_kw->second.begin(), it_kw->second.end(), result_ids.begin(), result_ids.end(), std::inserter(tmpset, tmpset.begin()));
		result_ids = tmpset;
		if(result_ids.empty()) return;
	}
	
	for(std::set<files_set::iterator>::iterator r = result_ids.begin(); r != result_ids.end() && results.size() < 15; r++) 
		results.push_back(**r);//*(cache.get<key_id>().find(*r)));
	*/
}

void SharedCache::ApplyKeyword(std::list<files_set::iterator>& lst, const std::string& kw, bool include)
{
	if(lst.empty()) return;
	
	std::map<std::string, std::set<files_set::iterator> > ::iterator it_kw = map_keywords.find(kw);
	
	if(include) {
		if(it_kw == map_keywords.end()) lst.clear();
		
		for(std::list<files_set::iterator>::iterator i = lst.begin(); i != lst.end();) {
			if(it_kw->second.find(*i) == it_kw->second.end()) i = lst.erase(i);
			else i++;
		}
	} else {
		if(it_kw == map_keywords.end()) return;
		
		for(std::list<files_set::iterator>::iterator i = lst.begin(); i != lst.end();) {
			if(it_kw->second.find(*i) != it_kw->second.end()) i = lst.erase(i);
			else i++;
		}
	}
}

void SharedCache::Save() 
{
	TRACE("Saving cache");
	std::ofstream of("lib.dat");
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++){
		of << i->hashed << "|";
		of << i->fullname << "|";
		of << itos64(i->size) << "|";
		if(!i->sha1.IsEmpty()) of << "sha1:" << i->sha1.GetHex() << "|";
		if(!i->md5.IsEmpty()) of << "md5:" << i->md5.GetHex() << "|";
		if(!i->ed2k.IsEmpty()) of << "ed2k:" << i->ed2k.GetHex() << "|";
		if(!i->ttr.IsEmpty()) of << "ttr:" << i->ttr.GetHex();
		of << std::endl;
	}
}

void SharedCache::BuildQueryHash(QueryHashTable& qh)
{
	qh.Reset();
	//MLock lock(mx);
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) {
		qh.AddString(i->fullname);
		if(!i->sha1.IsEmpty()) qh.AddExact("urn:sha1:" + i->sha1.GetBase32());
		if(!i->ttr.IsEmpty()) {
			qh.AddExact("urn:tree:tiger/:" + i->ttr.GetBase32());
			qh.AddExact("urn:ttr:" + i->ttr.GetBase32());
		}
		if(!i->md5.IsEmpty())qh.AddExact("urn:md5:" + i->md5.GetHex());
		if(!i->ed2k.IsEmpty())qh.AddExact("urn:ed2k:" + i->ed2k.GetHex());
	}
}

void SharedCache::Load()
{
	
	std::ifstream f("lib.dat");
	std::string s;
	while(f)
	{
		getline(f, s);
		if(!f) break;
		if(s.size() != 0){
			FileInfo fi;
			std::vector<std::string> parts;
			SplitStr(s, parts, "|");
			assert(parts.size() >= 3);
			fi.hashed = atoi(parts[0].c_str());
			fi.fullname = parts[1];
			fi.size = atoll(parts[2].c_str());
			
			for(int i = 3; i < parts.size(); i++) {
				int pos = parts[i].find(":");
				std::string prefix = parts[i].substr(0, pos);
				std::string postfix = parts[i].substr(pos + 1);
				if(prefix == "sha1") fi.sha1.SetFromHex(postfix);
				if(prefix == "md5") fi.md5.SetFromHex(postfix);
				if(prefix == "ttr") fi.ttr.SetFromHex(postfix);
				if(prefix == "ed2k") fi.ed2k.SetFromHex(postfix);
			}
			
			if(!fi.sha1.IsEmpty() && !fi.ttr.IsEmpty())
				fi.bp = HashBP(fi.sha1, fi.ttr);
			
			Add(fi);
		}
	}
	
/*	std::string dn = "kylie minogue -grow -\"santa baby\"";
	std::list <FileInfo> lst;
	Find(dn, lst);
	
	for(std::list <FileInfo>::iterator i = lst.begin(); i != lst.end(); i++) {
		std::cout << i->fullname << std::endl;
	}
	exit(0);
	*/
}

void SharedCache::RemoveByName(const std::string& fullname)
{
	files_set::iterator it = cache.get<key_fullname>().find(fullname);
	if(it == cache.get<key_fullname>().end()) return;
	
	std::set<std::string> keywords;
	ExtractKeywords(it->Name(), keywords);

	for(std::set<std::string>::iterator ikw = keywords.begin(); ikw != keywords.end(); ikw++) {
		std::map<std::string, std::set<files_set::iterator> >::iterator it_map;
		it_map = map_keywords.find(ToLower(*ikw));
		
		if(it_map == map_keywords.end()) continue;
		
		it_map->second.erase(it);
		if(it_map->second.empty())
			map_keywords.erase(it_map);
		
	}
	
/*	for(it_map = map_keywords.begin(); it_map != map_keywords.end(); it_map++) {
		std::set<files_set::iterator>::iterator i = it_map->second.find(it);
		if(i != it_map->second.end())
			it_map->second.erase(i);
	}*/
	cache.erase(it);
	//std::cout << "CACHE: " << cache.size() << "   MAP: " << map_keywords.size() << std::endl;

}
