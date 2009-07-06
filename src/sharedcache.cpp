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
#include "settings.h"

const time_t PERIOD_HASH = 7 * 24 * 60 * 60; //1 week

extern Verbose verb;
extern Settings settings;

/*void SharedCache::Show()
{
	FilesSet::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) {
		std::cout << i->hashed << "   " << i->RelativeName() << " " << i->size << " " << i->sha1.Encode() << " " << i->md5.Encode() << " " << i->ttr.Encode() << " " << i->bp.Encode()<< " " << i->ed2k.Encode()<<std::endl;
	}
}*/

void SharedCache::GetNames(std::set<std::string>& names) 
{
	FilesSet::iterator i;
	for(i = cache.begin(); i != cache.end(); i++)
		if(!i->partial) names.insert(i->name);

}

void SharedCache::Add(const std::string& file_name)
{
	SharedFile fi;
	fi.name = file_name;
	Add(fi);
}

SharedCache::SharedCache()
{
	kb_size = 0;
	files_count = 0;

}

bool operator<(const SharedCache::CachedIterator& it1, const SharedCache::CachedIterator& it2)
{
	return it1->id < it2->id;
}

void SharedCache::Add(SharedFile& fi)
{
	FilesSet::index_iterator<shr::id>::type i = cache.get<shr::id>().find(fi.id);
	if( i != get<shr::id>(cache).end() ) 
		Remove(fi.name);
	
	//generate unique id
	while(fi.id == INVALID_ID || get<shr::id>(cache).find(fi.id) != get<shr::id>(cache).end())
		fi.id = GenID();
	
	assert(cache.get<shr::name>().find(fi.name) == get<shr::name>(cache).end());
	std::pair<CachedIterator, bool> it = cache.get<shr::id>().insert(fi);
	files_count++;
	if(fi.hashed) 
	{
		std::set<std::string> keywords;
		ExtractKeywords(RelativeName(fi.name), keywords);
		for(std::set<std::string>::iterator i = keywords.begin(); i != keywords.end(); i++) 
			map_keywords[ToLower(*i)].insert(it.first);
	
		kb_size += fi.size / 1024;
	}
}

bool SharedCache::Update(const SharedFile& f)
{
	FilesSet::index_iterator<shr::id>::type i = get<shr::id>(cache).find(f.id);
	if( i != get<shr::id>(cache).end() ) 
		get<shr::id>(cache).replace(i, f);
	return i != get<shr::id>(cache).end();
	
}

bool SharedCache::GetToHash(SharedFile& sfile)
{
	FilesSet::index_iterator<shr::hashed>::type i = cache.get<shr::hashed>().begin();
	
	//skip partial files
	while (i != cache.get<shr::hashed>().end() && i->partial) ++i;
	
	if(i != cache.get<shr::hashed>().end() && i->hashed + PERIOD_HASH < time(0)) 
	{
		sfile = *i;
		return true;
	}
	
	return false;
}

void SharedCache::GetByDn(const std::string& dn, std::vector<SharedFile>& results)
{
	if(dn.size() < 3) return;
	
	std::string::size_type begin = 0, end = 0;
	bool include;
	std::list <std::string> incl, excl, incl_exact, excl_exact;
	//std::cout << "Got dname: " << dn << std::endl;
	while(begin < dn.size()) 
	{
		switch(dn[begin])
		{
			case '-': include = false; begin++; break;
			case '+': include = true; begin++; break;
			case ' ': begin++; continue;
			default: include = true;
		}
		
		if(begin >= dn.size()) break;
		if(dn[begin] == ' ') continue;
		
		char sep = ' ';
		bool exact = false;
		if(dn[begin] == '"') 
		{
			sep = '"';
			begin++;
			exact = true;
		}
		if(begin >= dn.size()) break;
		
		end = dn.find(sep, begin);
		end = (end != std::string::npos ? end : dn.size());
		assert(begin < end);
	
		if(end - begin > 2) 
		{
			const std::string range = dn.substr(begin, end - begin);
			if(include) 
			{
				if(exact) 
				{
					std::stringstream stream(range);
					std::string word;
					while(stream >> word) incl.push_back(word);
					incl_exact.push_back(range);
				}
				else incl.push_back(range);
			}
			else 
			{
				if(exact) excl_exact.push_back(range);
				else excl.push_back(range);
			}
		}
		
		begin = end + 1;
	}
	
	if(incl.empty()) return;
	
	std::list<CachedIterator> res_iterators;
	std::list<std::string>::iterator i = incl.begin();
	std::map<std::string, std::set<CachedIterator> > ::iterator it_kw = map_keywords.find(*i);
	if(it_kw == map_keywords.end()) return;
	std::copy(it_kw->second.begin(), it_kw->second.end(), std::back_inserter(res_iterators));
	
	i++;
	
	for(; i != incl.end() && !res_iterators.empty(); i++) ApplyKeyword(res_iterators, *i, true);
	for(i = excl.begin(); i != excl.end() && !res_iterators.empty(); i++) ApplyKeyword(res_iterators, *i, false);
	for(i = incl_exact.begin(); i != incl_exact.end() && !res_iterators.empty(); i++) 
	{
		for(std::list<CachedIterator>::iterator it_res = res_iterators.begin(); it_res != res_iterators.end();) 
		{
			if(ToLower(RelativeName((*it_res)->name)).find(*i) == std::string::npos) 
				it_res = res_iterators.erase(it_res);
			else it_res++;
		}
	}
	
	for(i = excl_exact.begin(); i != excl_exact.end() && !res_iterators.empty(); i++) 
	{
		for(std::list<CachedIterator>::iterator it_res = res_iterators.begin(); it_res != res_iterators.end();) 
		{
			if(ToLower(RelativeName((*it_res)->name)).find(*i) != std::string::npos) 
				it_res = res_iterators.erase(it_res);
			else it_res++;
		}
	}
	
	for(std::list<CachedIterator>::iterator r = res_iterators.begin(); r != res_iterators.end() && results.size() < 15; r++) 
		results.push_back(**r);//*(cache.get<shr::id>().find(*r)));

}

void SharedCache::ApplyKeyword(std::list<CachedIterator>& lst, const std::string& kw, bool include)
{
	if(lst.empty()) return;
	
	std::map<std::string, std::set<CachedIterator> > ::iterator it_kw = map_keywords.find(kw);
	
	if(include) 
	{
		if(it_kw == map_keywords.end()) lst.clear();
		
		for(std::list<CachedIterator>::iterator i = lst.begin(); i != lst.end();) 
		{
			if(it_kw->second.find(*i) == it_kw->second.end()) 
				i = lst.erase(i);
			else i++;
		}
	} 
	else 
	{
		if(it_kw == map_keywords.end()) return;
		
		for(std::list<CachedIterator>::iterator i = lst.begin(); i != lst.end();) 
		{
			if(it_kw->second.find(*i) != it_kw->second.end()) 
				i = lst.erase(i);
			else i++;
		}
	}
}

void SharedCache::Save() 
{
	verb.dev << "Saving cache" << verb.flush;
	TiXmlDocument xml_cache;
	FilesSet::iterator i;
	
	for(i = cache.begin(); i != cache.end(); i++)
	{
		TiXmlElement file( "file" );
		
		file.SetAttribute("name", i->name);
		file.SetAttribute("id", ToString(i->id));
		
		if(i->partial) 
			file.SetAttribute("partial", "yes");
		
		if(i->paused) 
			file.SetAttribute("paused", "yes");
	
		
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
		
		if( !i->sha1.Empty() ) 
		{
			TiXmlElement sha1( "sha1" );
			sha1.InsertEndChild( TiXmlText( i->sha1.Encode() ) );
			file.InsertEndChild(sha1);
		}
		
		if( !i->ttr.Empty() ) 
		{
			TiXmlElement ttr( "ttr" );
			ttr.InsertEndChild( TiXmlText( i->ttr.Encode() ) );
			file.InsertEndChild(ttr);
		}
		
		if( !i->md5.Empty() ) 
		{
			TiXmlElement md5( "md5" );
			md5.InsertEndChild( TiXmlText( i->md5.Encode() ) );
			file.InsertEndChild( md5 );
		}
		
		if( !i->ed2k.Empty() ) 
		{
			TiXmlElement ed2k( "ed2k" );
			ed2k.InsertEndChild( TiXmlText( i->ed2k.Encode() ) );
			file.InsertEndChild(ed2k);
		}
		
		if( !i->actual_name.empty() )
		{
			TiXmlElement actual( "actual" );
			actual.InsertEndChild( TiXmlText( i->actual_name ) );
			file.InsertEndChild(actual);
		}
		
		for(std::set<std::string>::iterator iname = i->known_names.begin(); iname != i->known_names.end(); ++iname)
		{
			TiXmlElement kname("kname");
			kname.InsertEndChild(TiXmlText(*iname));
			file.InsertEndChild(kname);
		}
		
		for(uint n = 0; n < i->sources.size(); ++n)
		{
			TiXmlElement source("source");
			source.InsertEndChild(TiXmlText(i->sources[n]));
			file.InsertEndChild(source);
		}
		
		xml_cache.InsertEndChild(file);
	}
	
	//xml_cache.Print();
	
	xml_cache.SaveFile( "share.dat" );
}

void SharedCache::BuildQueryHash(QueryHashTable& qh)
{
	qh.Reset();
	FilesSet::iterator i;
	for(i = cache.begin(); i != cache.end(); i++) 
	{
		qh.AddString(i->name);
		if(!i->sha1.Empty()) 
			qh.AddExact("urn:sha1:" + i->sha1.Encode());
		if(!i->ttr.Empty()) 
		{
			qh.AddExact("urn:tree:tiger/:" + i->ttr.Encode());
			qh.AddExact("urn:ttr:" + i->ttr.Encode());
		}
		if(!i->md5.Empty())
			qh.AddExact("urn:md5:" + i->md5.Encode());
		if(!i->ed2k.Empty())
			qh.AddExact("urn:ed2k:" + i->ed2k.Encode());
	}
}

void SharedCache::Load()
{
	TiXmlDocument xml_cache( "share.dat" );
	
	if( !xml_cache.LoadFile() ) 
	{
		verb.bas << "Error reading share.dat: " << xml_cache.ErrorDesc() << verb.flush;
		return;
	}
	
	for( TiXmlNode* p_node = xml_cache.FirstChild( "file" ); p_node; p_node = p_node->NextSibling() ) 
	{
		if( TiXmlElement* p = p_node->ToElement() ) 
		{
			SharedFile fi;
			const char* name = p->Attribute("name");
			if( !name ) continue;
			fi.name = name;
			
			const char* id = p->Attribute("id");
			if(id) fi.id = atoi(id);
			
			const char* partial = p->Attribute("partial");
			fi.partial = (partial && strlen(partial) == 3 && strcmp(partial, "yes") == 0);
			
			const char* paused = p->Attribute("paused");
			fi.paused = (paused && strlen(paused) == 3 && strcmp(paused, "yes") == 0);
			
			for( TiXmlNode* p_child = p->FirstChild(); p_child; p_child = p_child->NextSibling() ) 
			{
				if( TiXmlElement* p_el = p_child->ToElement() ) 
				{
					const char* val = p_el->GetText();
					if( !val ) continue;
					if( p_child->ValueStr() == "size" ) fi.size = atoll( val );
					if( p_child->ValueStr() == "hashed" ) fi.hashed = atoi( val );
					if( p_child->ValueStr() == "hits" ) fi.hits = atoi( val );
					if( p_child->ValueStr() == "requests" ) fi.requests = atoi( val );
					if( p_child->ValueStr() == "sha1" ) fi.sha1.Decode( val );
					if( p_child->ValueStr() == "ttr" ) fi.ttr.Decode( val );
					if( p_child->ValueStr() == "md5" ) fi.md5.Decode( val );
					if( p_child->ValueStr() == "ed2k" ) fi.ed2k.Decode( val );
					if( p_child->ValueStr() == "kname" ) fi.known_names.insert( val );
					if( p_child->ValueStr() == "source" ) fi.sources.push_back( val );
					if( p_child->ValueStr() == "actual" ) fi.actual_name = val;
				}
			}
			
			if(!fi.sha1.Empty() && !fi.ttr.Empty())
				fi.bp = Hashes::ComposeBP(fi.sha1, fi.ttr);
			
			Add(fi);
		}
		
	}
}
	
void SharedCache::Status(uint32 files, uint32 size) const
{
	files = files_count;
	size = kb_size;
}

void SharedCache::Remove(const std::string& name)
{
	Remove(Find<shr::name>(name));
}

void SharedCache::Remove(ID id)
{
	std::cout << "Removing id: " << id << std::endl;
	typedef std::set<std::string> StrSet;
	CachedIterator it = cache.get<shr::id>().find(id);
	if(it == cache.get<shr::id>().end()) return;
	
	StrSet keywords;
	ExtractKeywords(RelativeName(it->name), keywords);

	for(StrSet::iterator ikw = keywords.begin(); ikw != keywords.end(); ikw++) 
	{
		KeywordsMap::iterator it_map;
		it_map = map_keywords.find(ToLower(*ikw));
		
		if(it_map == map_keywords.end()) continue;
		
		it_map->second.erase(it);
		if(it_map->second.empty())
			map_keywords.erase(it_map);
		
	}
	
	kb_size -= it->size / 1024;
	files_count--;
	
	cache.get<shr::id>().erase(it);
}
	
