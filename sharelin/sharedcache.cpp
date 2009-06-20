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
#include "tinyxml.h"
#include <algorithm>
#include <iostream>
#include "verbose.h"

const time_t PERIOD_SCAN = 7 * 24 * 60 * 60; //1 week

extern Verbose verb;

std::string SharedFile::RelativeName() const
{
	std::string::size_type pos = name.find_last_of( '/' );
	return pos == std::string::npos ? name : name.substr( pos + 1 );
}

void SharedCache::Show()
{
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) {
		std::cout << i->hashed << "   " << i->RelativeName() << " " << i->size << " " << i->sha1.ToHex() << " " << i->md5.ToHex() << " " << i->ttr.ToHex() << " " << i->bp.ToHex()<< " " << i->ed2k.ToHex()<<std::endl;
	}
}

void SharedCache::GetFileNames(std::set<std::string>& filenames) 
{
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++)
		filenames.insert(i->name);

}

void SharedCache::Add(const std::string& file_name, bool partial)
{
	SharedFile f;
	f.name = file_name;
	f.partial = partial;
	f.id = GenID();

	Add(f);
}

SharedCache::SharedCache()
{
	kb_size = 0;
	files_count = 0;

}

bool operator<(const files_set::iterator& it1, const files_set::iterator& it2)
{
	return it1->name < it2->name;
}

ID SharedCache::GenID()
{
	ID id;
	
	do {
		id = ::GenID();
	} while(cache.get<key_id>().find(id) != cache.get<key_id>().end());
	
	return id;
}

SharedCache::id_iterator SharedCache::id_end()
{
	return get<key_id>(cache).end();
}

SharedCache::id_iterator SharedCache::Find(ID id)
{
	return cache.get<key_id>().find(id);
}

/*void SharedCache::Update(ID id, const FileMap& fmap)
{
	id_iterator i = Find(id);
	if(i != id_end()) {
		SharedFile f = *i;
		f.file_map = fmap;
		cache.get<key_id>().replace(i, f);
	}
}

void SharedCache::Update(ID id, const TigerTree& tree)
{
	id_iterator i = Find(id);
	if(i != id_end()) {
		SharedFile f = *i;
		f.tiger_tree = tree;
		cache.get<key_id>().replace(i, f);
	}
}*/

void SharedCache::Add(SharedFile fi)
{
	//assert(fi.size > 0);
	files_set::index_iterator<key_name>::type i = cache.get<key_name>().find(fi.name);
	if( i != get<key_name>(cache).end() ) {
		RemoveByName(fi.name);
	}
	assert(cache.get<key_name>().find(fi.name) == get<key_name>(cache).end());
	std::pair<files_set::iterator, bool> it = cache.insert(fi);
	files_count++;
	if(fi.hashed) {
		std::set<std::string> keywords;
		ExtractKeywords(fi.RelativeName(), keywords);
		for(std::set<std::string>::iterator i = keywords.begin(); i != keywords.end(); i++) {
			map_keywords[ToLower(*i)].insert(it.first);
		}
	
		kb_size += fi.size / 1024;
	}
}

void SharedCache::Update(const SharedFile& f)
{
	id_iterator i = Find(f.id);
	if(i != id_end()) cache.get<key_id>().replace(i, f);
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
		if(i->hashed + 7 * 24 * 60 * 60 < uint32(time(0))) {
			filename = i->name;
			RemoveByName(i->name);
			return true;
		}
	}
	return false;
}

std::string SharedCache::GetOutdated()
{
	std::string name;
	
	files_set::index_iterator<key_sha1>::type i = cache.get<key_hashed>().begin();
	while(i != cache.get<key_hashed>().end() && i->partial) i++;
	
	if(i != cache.get<key_hashed>().end() && Since(i->hashed) >= PERIOD_SCAN) name = i->name;
	
	return name;
}

bool SharedCache::FindByHash(const HashSHA1& sha1, SharedFile& fi) const
{
	files_set::index_iterator<key_sha1>::type i = cache.get<key_sha1>().find(sha1);
	if(i == get<key_sha1>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashMD5& md5, SharedFile& fi) const
{
	files_set::index_iterator<key_md5>::type i = cache.get<key_md5>().find(md5);
	if(i == get<key_md5>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashED2K& ed2k, SharedFile& fi) const
{
	files_set::index_iterator<key_ed2k>::type i = cache.get<key_ed2k>().find(ed2k);
	if(i == get<key_ed2k>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashTTR& ttr, SharedFile& fi) const
{
	files_set::index_iterator<key_ttr>::type i = cache.get<key_ttr>().find(ttr);
	if(i == get<key_ttr>(cache).end()) return false;
	fi = *i;
	return true;
}

bool SharedCache::FindByHash(const HashBP& bp, SharedFile& fi) const
{
	files_set::index_iterator<key_bp>::type i = cache.get<key_bp>().find(bp);
	if(i == get<key_bp>(cache).end()) return false;
	fi = *i;
	return true;
}

void SharedCache::Find(const std::string& dn, std::vector<SharedFile>& results)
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
			if(ToLower((*it_res)->RelativeName()).find(*i) == std::string::npos) it_res = res_iterators.erase(it_res);
			else it_res++;
		}
	}
	
	for(i = excl_exact.begin(); i != excl_exact.end() && !res_iterators.empty(); i++) {
		for(std::list<files_set::iterator>::iterator it_res = res_iterators.begin(); it_res != res_iterators.end();) {
			if(ToLower((*it_res)->RelativeName()).find(*i) != std::string::npos) it_res = res_iterators.erase(it_res);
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
		results.push_back(**r);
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
	verb.dev << "Saving cache" << verb.flush;
	TiXmlDocument xml_cache;
	files_set::iterator i;
	
	for(i = cache.begin(); i != cache.end(); i++){
		TiXmlElement file( "file" );
		
		file.SetAttribute("name", i->name);
		file.SetAttribute("id", ToString(i->id));
		
		TiXmlElement size( "size" );
		size.InsertEndChild( TiXmlText( ToString( i->size ) ) );
		file.InsertEndChild( size );
		
		TiXmlElement hashed( "hashed" );
		hashed.InsertEndChild( TiXmlText( ToString( i->hashed ) ) );
		file.InsertEndChild( hashed );
		
		TiXmlElement hits( "hits" );
		hits.InsertEndChild( TiXmlText( ToString( i->hits ) ) );
		file.InsertEndChild( hits );
		
		TiXmlElement requests( "requests" );
		requests.InsertEndChild( TiXmlText( ToString( i->requests ) ) );
		file.InsertEndChild( requests );
		
		if( !i->sha1.Empty() ) {
			TiXmlElement sha1( "sha1" );
			sha1.InsertEndChild( TiXmlText( i->sha1.ToBase32() ) );
			file.InsertEndChild(sha1);
		}
		
		if( !i->ttr.Empty() ) {
			TiXmlElement ttr( "ttr" );
			ttr.InsertEndChild( TiXmlText( i->ttr.ToBase32() ) );
			file.InsertEndChild(ttr);
		}
		
		if( !i->md5.Empty() ) {
			TiXmlElement md5( "md5" );
			md5.InsertEndChild( TiXmlText( i->md5.ToHex() ) );
			file.InsertEndChild( md5 );
		}
		
		if( !i->ed2k.Empty() ) {
			TiXmlElement ed2k( "ed2k" );
			ed2k.InsertEndChild( TiXmlText( i->ed2k.ToHex() ) );
			file.InsertEndChild(ed2k);
		}
		
		xml_cache.InsertEndChild(file);
/*		of << i->hashed << "|";
		of << i->name << "|";
		of << itos64(i->size) << "|";
		if(!i->sha1.IsEmpty()) of << "sha1:" << i->sha1.ToHex() << "|";
		if(!i->md5.IsEmpty()) of << "md5:" << i->md5.ToHex() << "|";
		if(!i->ed2k.IsEmpty()) of << "ed2k:" << i->ed2k.ToHex() << "|";
		if(!i->ttr.IsEmpty()) of << "ttr:" << i->ttr.ToHex();
		of << std::endl;*/
	}
	
	//xml_cache.Print();
	
	xml_cache.SaveFile( "share.dat" );
	
	

	
//	TRACE("Saving cache");
/*	std::ofstream of("lib.dat");
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++){
		of << i->hashed << "|";
		of << i->name << "|";
		of << itos64(i->size) << "|";
		if(!i->sha1.IsEmpty()) of << "sha1:" << i->sha1.ToHex() << "|";
		if(!i->md5.IsEmpty()) of << "md5:" << i->md5.ToHex() << "|";
		if(!i->ed2k.IsEmpty()) of << "ed2k:" << i->ed2k.ToHex() << "|";
		if(!i->ttr.IsEmpty()) of << "ttr:" << i->ttr.ToHex();
		of << std::endl;
	}
*/
}

UserShare SharedCache::GetUserShare()
{
	UserShare sh;
		
	for( files_set::iterator i = cache.begin(); i != cache.end(); i++ ) 
		sh.insert( *i );
	
	return sh;
}

void SharedCache::BuildQueryHash(QueryHashTable& qh)
{
	qh.Reset();
	//MLock lock(mx);
	files_set::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) {
		qh.AddString(i->name);
		if(!i->sha1.Empty()) qh.AddExact("urn:sha1:" + i->sha1.ToBase32());
		if(!i->ttr.Empty()) {
			qh.AddExact("urn:tree:tiger/:" + i->ttr.ToBase32());
			qh.AddExact("urn:ttr:" + i->ttr.ToBase32());
		}
		if(!i->md5.Empty())qh.AddExact("urn:md5:" + i->md5.ToHex());
		if(!i->ed2k.Empty())qh.AddExact("urn:ed2k:" + i->ed2k.ToHex());
	}
}

void SharedCache::Load()
{
	TiXmlDocument xml_cache( "share.dat" );
	
	if( !xml_cache.LoadFile() ) {
		verb.bas << "Error reading share.dat: " << xml_cache.ErrorDesc() << verb.flush;
		return;
	}
	
	for( TiXmlNode* p_node = xml_cache.FirstChild( "file" ); p_node; p_node = p_node->NextSibling() ) {
		if( TiXmlElement* p = p_node->ToElement() ) {
			SharedFile fi;
			
			const char* name = p->Attribute( "name" );
			if( !name ) continue;
			fi.name = name;
			
			const char* id = p->Attribute("id");
			if(!id) continue;
			fi.id = atoi(id);
			
			for( TiXmlNode* p_child = p->FirstChild(); p_child; p_child = p_child->NextSibling() ) {
				if( TiXmlElement* p_el = p_child->ToElement() ) {
					const char* val = p_el->GetText();
					if( !val ) continue;
					if( p_child->ValueStr() == "size" ) fi.size = atoll( val );
					if( p_child->ValueStr() == "hashed" ) fi.hashed = atoi( val );
					if( p_child->ValueStr() == "hits" ) fi.hits = atoi( val );
					if( p_child->ValueStr() == "requests" ) fi.requests = atoi( val );
					if( p_child->ValueStr() == "sha1" ) fi.sha1.FromBase32( val );
					if( p_child->ValueStr() == "ttr" ) fi.ttr.FromBase32( val );
					if( p_child->ValueStr() == "md5" ) fi.md5.FromHex( val );
					if( p_child->ValueStr() == "ed2k" ) fi.ed2k.FromHex( val );
				}
			}
			
//			const char* size = p->Attribute( "size" );
//			if( size ) fi.size = atoll( size );
			
//			const char* hashed = p->Attribute( "hashed" );
//			if( hashed ) fi.hashed = atoi( hashed );
			
//			if( name ) std::cout << "Loaded: " << name << std::endl;
			
			//SharedFile fi;
			if(!fi.sha1.Empty() && !fi.ttr.Empty())
				fi.bp = HashBP(fi.sha1, fi.ttr);
			
			Add(fi);
/*		std::cout << fi.name << std::endl;
		std::cout << fi.size << std::endl;
		std::cout << fi.hashed << std::endl;
		if( !fi.sha1.Empty() ) std::cout << fi.sha1.ToBase32() << std::endl;
		if( !fi.ttr.Empty() ) std::cout << fi.ttr.ToBase32() << std::endl;
		if( !fi.md5.Empty() ) std::cout << fi.md5.ToHex() << std::endl;
		if( !fi.ed2k.Empty() ) std::cout << fi.ed2k.ToHex() << std::endl;
		std::cout << std::endl;
			*/
		}
		
	}

/*	std::ifstream f("lib.dat");
	std::string s;
	while(f)
	{
		getline(f, s);
		if(!f) break;
		if(s.size() != 0){
			SharedFile fi;
			std::vector<std::string> parts;
			SplitStr(s, parts, "|");
			assert(parts.size() >= 3);
			fi.hashed = atoi(parts[0].c_str());
			fi.name = parts[1];
			fi.size = atoll(parts[2].c_str());
			
			for(int i = 3; i < parts.size(); i++) {
				int pos = parts[i].find(":");
				std::string prefix = parts[i].substr(0, pos);
				std::string postfix = parts[i].substr(pos + 1);
				if(prefix == "sha1") fi.sha1.FromHex(postfix);
				if(prefix == "md5") fi.md5.FromHex(postfix);
				if(prefix == "ttr") fi.ttr.FromHex(postfix);
				if(prefix == "ed2k") fi.ed2k.FromHex(postfix);
			}
			
			if(!fi.sha1.Empty() && !fi.ttr.Empty())
				fi.bp = HashBP(fi.sha1, fi.ttr);
			
			Add(fi);
		}
	}
*/	
}

void SharedCache::RemoveByName(const std::string& name)
{
	files_set::iterator it = cache.get<key_name>().find(name);
	if(it == cache.get<key_name>().end()) return;
	
	std::set<std::string> keywords;
	ExtractKeywords(it->RelativeName(), keywords);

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
	
void SharedCache::IncreaseHits(const std::string& name)
{
	files_set::iterator it = cache.get<key_name>().find(name);
	if(it == cache.get<key_name>().end()) return;
	SharedFile fi = *it;
	fi.hits++;
	cache.get<key_name>().replace(it, fi);
	
}
void SharedCache::IncreaseRequests(const std::string& name)
{
	files_set::iterator it = cache.get<key_name>().find(name);
	if(it == cache.get<key_name>().end()) return;
	SharedFile fi = *it;
	fi.requests++;
	cache.get<key_name>().replace(it, fi);
	
}

