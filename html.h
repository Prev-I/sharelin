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

#ifndef HTML_H
#define HTML_H

#include <iostream>
#include <sstream>
#include <vector>
#include <string>

namespace html {

enum Align {DEFAULT, LEFT, CENTER, RIGHT, TOP, MIDDLE, BOTTOM};


class Item {
public:
	virtual std::string Get() const = 0;
};

class Container {
	std::vector<std::string> items;

protected:
	int Size() const;
	std::string GetItem(int n) const;
public:
	virtual void Add(const Item& item);
	void Add(const std::string& item);
	virtual void Add(const Container& cnt);
	std::string Get() const;
	Container();
	Container(const Item& item);
	virtual void Clear();
};

class Page: public Container {
public:
	std::string title;
	std::string style;
	virtual std::string Get() const;
	Page(std::string s = "");
	virtual void Clear();
};

class Horizontal {
public:
	Align align;
	virtual std::string GetAlign(const std::string& str) const;
	Horizontal(Align pos = DEFAULT);
};

class Label: public Item, virtual public Horizontal {
public:
	std::string value;
	bool bold;
	
	virtual std::string Get() const;
	Label(std::string s, bool b = false, Align pos = DEFAULT);
	Label();
};

class Cell: public Item, virtual public Container, public Horizontal{
public:
	std::string bgcolor;
	std::string width;
	Align valign;
	virtual std::string Get() const;
	Cell(const Item& item, Align ha, Align va);
	Cell(const Item& item, std::string cl = "");
	Cell();
	Cell(std::string s, std::string w = "");
};


class Row: public Item {
private:
	std::vector <Cell> cells;
public:
	std::string bgcolor;
	
	virtual std::string Get() const;
	void Clear();
	virtual void Add(const Cell& cell);
	void SetBGColor(std::string col = "");
	Row();
	Row(const Cell& cell);
};

class Table: public Item, public Horizontal {
	std::vector <Row> rows;
public:
	std::string height;
	std::string width;
	std::string spacing;
	std::string padding;
	std::string border;
	std::string altcolor1;
	std::string altcolor2;
	
	void SetColorAlteration(std::string s1 = "", std::string s2 = "");
	virtual std::string Get() const;
	void Clear();
	void Add(const Row& row);
	
	Table(std::string bord = "", std::string h = "", std::string w = "", std::string cs = "", std::string cp = "", Align pos = DEFAULT);
};

class Image: public Item, public Horizontal {
	std::string src;
public:
	virtual std::string Get() const;
	Image(std::string s = "", Align pos = DEFAULT);
};

class Link: public Item, public Horizontal {
	std::string object;
	std::string link;
	std::string target;
	
public:
	virtual std::string Get() const;
	Link(std::string lnk = "", std::string obj = "", Align pos = DEFAULT, std::string trg = "");
	Link(std::string lnk, const Item& obj, Align pos = DEFAULT);
};

class LBreak: public Item
{
public:
	std::string Get() const;
};

class Header: public Item, public Horizontal {
public:
	int size;
	std::string value;
	
	virtual std::string Get() const;
	Header(std::string str = "", int sz = 1, Align pos = DEFAULT);
};
}

#endif //HTML_H

