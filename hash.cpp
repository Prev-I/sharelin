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

#include "assert.h"
#include "md5.h"
#include "sha1.h"
#include "ttr.h"
#include <fcntl.h>
#include "hash.h"
#include "ed2khash.h"
#include <iostream>

Hash::Hash(const Hash& h)
{
	size = h.size;
	if(h.Empty())
		p_hash = 0;
	else {
		p_hash = new byte[size];
		memcpy(p_hash, h.p_hash, size);
	}
}

int Compare(const Hash& h1, const Hash& h2)
{
	assert(h1.size == h2.size);
	
	if(h1.Empty() && h2.Empty()) return 0; //both empty
	if(h1.Empty()) return -1;
	if(h2.Empty()) return 1; //only one is empty
	
	return memcmp(h1.p_hash, h2.p_hash, h1.size);
}



Hash& Hash::operator=(const Hash& h)
{
	if(&h == this) return *this;
	
	if(p_hash) delete[] p_hash;
	
	size = h.size;
	
	if(h.Empty())
		p_hash = 0;
	else {
		p_hash = new byte[size];
		memcpy(p_hash, h.p_hash, size);
	}
	
	return *this;
}
Hash::~Hash()
{ 
	if(p_hash) delete[] p_hash; 
}

std::string Hash::GetHex() const
{
	assert(p_hash);
	return BinToHex(p_hash, size);
}

std::string Hash::GetBase32() const
{
	assert(p_hash);
	return BinToBase32(p_hash, size);
}

bool Hash::SetFromHex(const std::string& hex)
{
	if(hex.size() != size * 2) return false;
	
	if( !p_hash ) p_hash = new byte[size];

	byte* buf = new byte[hex.size()];
	int n = HexToBin(hex, buf);
	if(n == 0) {
		delete [] buf;
		return false;
	}
	memcpy(p_hash, buf, n);
	delete[] buf;
	return true;
}

bool Hash::SetFromBase32(const std::string& base32)
{
	if( !p_hash ) p_hash = new byte[size];

	byte* buf = new byte[base32.size()];
	int n;
	if(base32.size()==39) n = Base32ToBin(base32+ "A", buf);
	else n = Base32ToBin(base32, buf);
	if(n < 0) {
		delete[] buf;
		Clear();
		return false;
	}
	memcpy(p_hash, buf, n);
	delete[] buf;
	return true;
}

Hash::Hash(const byte* h, int n)
{
	size = n;
	p_hash = new byte[size];
	memcpy(p_hash, h, n);
	
}

void Hash::Set(const byte* p)
{
	if( !p_hash ) p_hash = new byte[size];

	memcpy(p_hash, p, size);
}

Hash::Hash(int n)
{
	size = n;
	p_hash = 0;
//	p_hash = new byte[n];
//	memset(p_hash, 0, n);
}

bool Hash::Empty() const
{
	return p_hash == 0;
/*	byte* p = p_hash;
	for(int i = 0; i < size; i++, p++) 
		if(*p) 
			return false;
	return true;*/
}

void Hash::Clear()
{
	if(p_hash) {
		delete[] p_hash;
		p_hash = 0;
	}
}

const byte* Hash::Get() const
{
	assert(p_hash);
	
	return p_hash;
}

int HashSHA1::Size()
{
	return 20;
}

int HashMD5::Size()
{
	return 16;
}

int HashTTR::Size()
{
	return 24;
}

int HashBP::Size()
{
	return 44;
}

int HashED2K::Size()
{
	return 16;
}

HashSHA1::HashSHA1(const byte* p_hash):Hash(p_hash, Size())
{
}

HashMD5::HashMD5(const byte* p_hash):Hash(p_hash, Size())
{
}

HashTTR::HashTTR(const byte* p_hash):Hash(p_hash, Size())
{
}

HashED2K::HashED2K(const byte* p_hash):Hash(p_hash, Size())
{
}

HashBP::HashBP(const HashSHA1& sha1, const HashTTR& ttr):Hash(Size())
{
	if(!sha1.Empty() && !ttr.Empty())
		Set(sha1, ttr);
}

HashSHA1::HashSHA1(const std::string& str): Hash(Size())
{
	SetFromBase32(str);
}

HashMD5::HashMD5(const std::string& str): Hash(Size())
{
	SetFromHex(str);
}

HashTTR::HashTTR(const std::string& str): Hash(Size())
{
	SetFromBase32(str);
}

HashED2K::HashED2K(const std::string& str): Hash(Size())
{
	SetFromHex(str);
}

HashBP::HashBP(const std::string& str): Hash(Size())
{
	SetFromBase32(str);
}

void HashBP::Set(const HashSHA1& sha1, const HashTTR& ttr)
{
	assert(!sha1.Empty() && !ttr.Empty());
	
	byte* p = new byte[44];
	memcpy(p, sha1.Get(), 20);
	memcpy(p + 20, ttr.Get(), 24);
	Hash::Set(p);
	delete[] p;
}

HashSHA1 HashBP::GetSHA1() const 
{
	HashSHA1 sha1;
	if(!Empty()) sha1.Set(Get());
	return sha1;
}

HashTTR HashBP::GetTTR() const 
{
	HashTTR ttr;
	if(!Empty()) ttr.Set(Get() + 20);
	return ttr;
}

HashBP::HashBP(const byte* p_hash):Hash(p_hash, Size())
{
	Hash::Set(p_hash);
}
	
std::string HashBP::GetBase32() const {
	const byte* p = Get();
	HashSHA1 sha1(p);
	HashTTR ttr(p + 20);
	return sha1.GetBase32() + "." + ttr.GetBase32();
}

bool HashBP::SetFromBase32(const std::string& base32) 
{
	//54E3O63PRVRXSAZYF5UIGO5R6JCANDKL.BOK5MVAZRWC3W55TPSRRYC37QWYFCVKNV2JZ4HY
	if(base32.size() < 72) return false;
	std::string::size_type pos_ttr = base32.find(".");
	if(pos_ttr == std::string::npos) pos_ttr = 33;
	else pos_ttr++;
	HashSHA1 sha1;
	HashTTR ttr;
	if( !(sha1.SetFromBase32(base32.substr(0, 32)) && ttr.SetFromBase32(base32.substr(pos_ttr, 39))))
		return false;
	Set(sha1, ttr);
	return true;
}


bool operator==(const HashSHA1& h1, const HashSHA1& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) == 0;
}

bool operator==(const HashMD5& h1, const HashMD5& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) == 0;
}

bool operator==(const HashTTR& h1, const HashTTR& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) == 0;
}

bool operator==(const HashBP& h1, const HashBP& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) == 0;
}

bool operator==(const HashED2K& h1, const HashED2K& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) == 0;
}

bool operator!=(const HashSHA1& h1, const HashSHA1& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) != 0;
}

bool operator!=(const HashMD5& h1, const HashMD5& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) != 0;
}

bool operator!=(const HashTTR& h1, const HashTTR& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) != 0;
}

bool operator!=(const HashBP& h1, const HashBP& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) != 0;
}

bool operator!=(const HashED2K& h1, const HashED2K& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) != 0;
}

bool operator<(const HashSHA1& h1, const HashSHA1& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) < 0;
}

bool operator<(const HashMD5& h1, const HashMD5& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) < 0;
}

bool operator<(const HashTTR& h1, const HashTTR& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) < 0;
}

bool operator<(const HashBP& h1, const HashBP& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) < 0;
}

bool operator<(const HashED2K& h1, const HashED2K& h2)
{
	return Compare( static_cast<Hash>(h1), static_cast<Hash>(h2) ) < 0;
}

HashSHA1::HashSHA1():Hash(Size())
{
}

HashMD5::HashMD5():Hash(Size())
{
}

HashTTR::HashTTR():Hash(Size())
{
}

HashBP::HashBP():Hash(Size())
{
}

HashED2K::HashED2K():Hash(Size())
{
}

bool HashFile(const char* fname, int64* p_size, HashSHA1* p_sha1, HashMD5* p_md5, HashTTR* p_ttr, HashBP* p_bp, HashED2K* p_ed2k, uint rate) 
{
	const int buf_size = 1024;
	//uint delay = 0;
	//if(rate) delay = 1000000 / ( rate ); //rate in KB, buf_size = 1KB
	//std::cout << "delay: " << delay << std::endl;
	char buf[buf_size];
	int n;
	if(p_size) *p_size = 0;
	
	SHA1Context 	ctx_sha1;
	md5_state_t 	ctx_md5;
	TT_CONTEXT 	ctx_ttr;
	ed2k_ctx_t	ctx_ed2k;
	
	SHA1Reset	( &ctx_sha1 );
	md5_init	( &ctx_md5 );
	tt_init	( &ctx_ttr );
	ed2k_init ( &ctx_ed2k );
	
	
	int f = open(fname, O_RDONLY);
	if(f < 0) return false;
	
	uint current_rate = 0;
	time_t current_time = time(0);
	while((n = read(f, buf, buf_size)) > 0){
		if(rate) {
			current_rate++;
			while(current_rate >= rate && current_time == time(0)) usleep(1);
			if(current_time != time(0)) {
				current_time = time(0);
				current_rate = 0;
			}
		//	usleep(delay);
		}
		if(p_size){ *p_size += n;
//			std::cout << *p_size / 1024 << std::endl;
		}
		if(p_sha1) SHA1Input	(&ctx_sha1, (uint8_t*)buf, n);	
		if(p_md5)  md5_append	(&ctx_md5, (md5_byte_t*)buf, n);	
		if(p_ttr)  tt_update	(&ctx_ttr, (byte*)buf, n);	
		if(p_ed2k) ed2k_update	(&ctx_ed2k, (unsigned char*)buf, n);
	}
	close(f);
	if(n < 0) return false;
	
	SHA1Result(&ctx_sha1, (uint8_t*)buf);
	if(p_sha1) p_sha1->Set((byte*)buf);
	
	md5_finish(&ctx_md5, (md5_byte_t*)buf);
	if(p_md5) p_md5->Set((byte*)buf);
	
	tt_digest(&ctx_ttr, (byte*)buf);
	if(p_ttr) p_ttr->Set((byte*)buf);
	
	if(p_sha1 && p_ttr && p_bp)
		*p_bp = HashBP(*p_sha1, *p_ttr);
	
	ed2k_finish(&ctx_ed2k, (byte*)buf);
	if(p_ed2k) p_ed2k->Set((byte*)buf);
	
	return true;
}

void ComposeHash(HashSHA1& sha1, HashTTR& ttr, HashBP& bp)
{
	if(sha1.Empty() && !bp.Empty()) sha1 = bp.GetSHA1();
	if(ttr.Empty() && !bp.Empty()) ttr = bp.GetTTR();
	
	if( !(sha1.Empty() || ttr.Empty()) && bp.Empty())
		bp.Set(sha1, ttr);
}


