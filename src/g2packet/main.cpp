#include <iostream>
#include "packet.hpp"
#include <stdio.h>

void PrintHex(const char* buf, int len, bool new_line = true)
{
 	for(int i = 0; i < len; i++){
		printf("%02X ", buf[i]);
 	}
  	if(new_line) std::cout << std::endl;
}

void Print(Reader r, std::string space)
{
	//std::cout << r.Type() << std::endl;
	while(r.Next())
	{
		std::cout << space << char(r.Type()) << std::endl;
		Print(r.Follow(), space + "   ");
	}
	std::cout << space << "PL" << r.BytesLeft() << std::endl;

	/*for(; r.AtPacket(); ++r)
	{
		std::cout << space << r.Type() << std::endl;
		Print(r.GetReader(), space + "   ");
	}
	std::cout << space << "PL" << r.BytesLeft() << std::endl;
	*/
}

void Print(const Packet& pk)
{
	std::cout << "********************" << std::endl;
	Reader r(pk);
	std::cout << char(r.Type()) << std::endl;
	Print(r, "   ");
}


int main()
{
	Packet pk;
	Writer w(pk);
	w.Begin('V');
		w.Begin('X');
			w.Begin('Z');
			w.Close('Z');
			w.Pod('Y');
		w.Close('X');
		w.Pod('B');
		w.Pod('C');
	w.Close('V');

	/*
	w.Begin('V');
		w.Begin('Z');
		//w.Pod('X');
		w.End('Z');

		w.Pod('B');
		w.Pod('C');
	w.End('V');
	*/

	//w.AddPacket('A');
	//w.Pod('B');
	//w.ClosePacket('A');
	//w.Pod('C');
	//pk.Pack(w);


	PrintHex(pk.Bytes(), pk.Size());
	Print(pk);
}

