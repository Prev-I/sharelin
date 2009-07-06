#ifndef LINK_H
#define LINK_H

#include "hashes.h"
#include "types.h"
#include <vector>
#include <string>

struct DescriptiveFileInfo;

bool TranslateLink(std::string link, DescriptiveFileInfo& req);
bool FromEd2k(const std::string& str, DescriptiveFileInfo& req);
bool FromMagnet(const std::string& str, DescriptiveFileInfo& req);

/*class Link
{
	enum HashType {UNKNOWN = 0, ED2K, SHA1, BP, TTR, MD5};
	HashType GetHashType(const std::string& str);
	
	std::string name;
	int64 size;
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashED2K ed2k;
	std::vector <address4> sources; //FIXME dns?
	std::string exact_source;

public:
	Link(): size(0) {}
	void Clear();
	bool FromString(std::string url);
	bool FromStringEd2k(const std::string& str);
	bool FromStringMagnet(const std::string& str);
	void AddHash(const HashSHA1& hash);
	void AddHash(const HashTTR& hash);
	void AddHash(const HashMD5& hash);
	void AddHash(const HashED2K& hash);
	void AddHash(const HashBP& hash);
	void SetName(const std::string& str);
	void SetSize(int64 sz);
	void AddSource(const address4& addr);
	
	std::vector <address4> GetSources() const;
	HashSHA1 GetSHA1() const;
	HashTTR  GetTTR() const;
	HashMD5  GetMD5() const;
	HashBP   GetBP() const;
	HashED2K GetED2K() const;
	std::string Name() const;
	int64 Size() const;
		
};
*/

#endif //LINK_H
