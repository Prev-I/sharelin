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

#include "html.h"

namespace html {
int Container::Size() const
{
	return items.size();
}
	
std::string Container::GetItem(int n) const
{
	return items[n];
}

void Container::Add(const Item& item)
{
	items.push_back(item.Get());		
}
	
void Container::Add(const std::string& item)
{
	items.push_back(item);		
}
	
void Container::Add(const Container& cnt)
{
	copy(cnt.items.begin(), cnt.items.end(), back_inserter(items));
}
	
std::string Container::Get() const 
{
	std::string str;
	for(int i = 0; i < items.size(); i++)
		str += items[i];
	return str;
}
	
Container::Container() {}
	
Container::Container(const Item& item) 
{
	items.push_back(item.Get());
}
	
void Container::Clear()
{
	items.clear();
}

std::string Page::Get() const
{
	std::string s;
	s += "<HTML>\n";
				//"<STYLE type=\"text/css\">body {overflow-y:scroll;}</STYLE>";
	s += "<HEAD>\n";
	if(!style.empty()) s += "<STYLE type=\"text/css\">" + style + "</STYLE>";
	s += "<TITLE>" + title + "</TITLE>\n";
	s += "</HEAD>\n";
	s += "<BODY>\n";
	for(int i = 0; i < Size(); i++) 
		s += GetItem(i) + "\n";
	s += "</BODY>\n";
	s += "</HTML>\n";
	return s;
}
	
Page::Page(std::string s): title(s) 
{
}
	
void Page::Clear()
{
	title.clear();
	style.clear();
	Container::Clear();
}

std::string Horizontal::GetAlign(const std::string& str) const
{
	if(align == DEFAULT) 
		return str;
	
	std::string s;
	s += "<DIV align = ";
	switch (align) {
		case LEFT:
			s += "left";
			break;
		case CENTER:
			s += "center";
			break;
		case RIGHT:
			s += "right";
			break;
	}
	
	s += ">";
	s += str;
	s += "</DIV>";
	return s;
}

Horizontal::Horizontal(Align pos): align(pos) {};


std::string Label::Get() const
{
	std::string s;
	
	if(bold) s += "<B>";
	
	s += value;
	
	if(bold) s += "</B>";
	
	
	return GetAlign(s);
}
	
Label::Label(std::string s, bool b, Align pos):
			value(s), bold(b), Horizontal(pos) {}
	
Label::Label() {};

std::string Cell::Get() const
{
	std::string s;
	s = "<TD";
	if(!bgcolor.empty())
		s += " bgcolor = " + bgcolor;
	if(!width.empty())
		s += " width = " + width;
	switch(valign) {
		case TOP:
			s += " valign = top";
			break;
		case MIDDLE:
			s += " valign = middle";
			break;
		case BOTTOM:
			s += " valign = bottom";
			break;
	}
	s += ">";
	
	std::string sitems;
	for(int i = 0; i < Size(); i++) 
		sitems += GetItem(i);
	
	s += GetAlign(sitems);
	
	s += "</TD>";
	
	return s;
}

Cell::Cell(const Item& item, Align ha, Align va):
			Horizontal(ha), valign(va)
{
	Add(item);
}

Cell::Cell(const Item& item, std::string cl): 
			Container(item), bgcolor(cl) {}
	
Cell::Cell() {}
Cell::Cell(std::string s, std::string w) {
	Add(s);
	width = w;
}

std::string Row::Get() const 
{
	std::string s;
	
	s += "<TR";
	if(bgcolor.empty()) s += ">";
	else s += " bgcolor = " + bgcolor + ">";
	
	for(int i = 0; i < cells.size(); i++) {
		s += cells[i].Get();
	}
	
	s += "</TR>\n";
	
	return s;
}
	
void Row::Clear() 
{
	cells.clear();
}
	
void Row::Add(const Cell& cell) 
{
	cells.push_back(cell);
}
	
void Row::SetBGColor(std::string col)
{
	bgcolor = col;
}
	
Row::Row() {}
	
Row::Row(const Cell& cell) 
{
	Add(cell);
}

void Table::SetColorAlteration(std::string s1, std::string s2)
{
	altcolor1 = s1;
	altcolor2 = s2;
}
	
std::string Table::Get() const
{
	std::string s;
	
	s += "<TABLE ";
	
	if(!border.empty()) s += "border = " + border + " ";
	if(!height.empty()) s += "height = " + height + " ";
	if(!width.empty()) s += "width = " + width + " ";
	if(!spacing.empty()) s += "cellspacing = " + spacing + " ";
	if(!padding.empty()) s += "cellpadding = " + padding + " ";
	
	s += ">\n";
	for(int i = 0; i < rows.size(); i++) {
		Row tmp = rows[i];
		tmp.SetBGColor(i % 2 ? altcolor1 : altcolor2);
		s += tmp.Get();
	}
	
	s += "</TABLE>\n";		
	
	return GetAlign(s);
}

void Table::Clear() 
{
	rows.clear();
}
	
void Table::Add(const Row& row) 
{
	rows.push_back(row);
}
	
Table::Table(std::string bord, std::string h, std::string w, std::string cs, std::string cp, Align pos):
			border(bord), height(h), width(w), spacing(cs), padding(cp), Horizontal(pos)
	{}


std::string Image::Get() const 
{
	std::string s = "<IMG border = 0 src = " + src + ">";
	
	return GetAlign(s);
}
	
Image::Image(std::string s, Align pos):
			src(s), Horizontal(pos) {};


std::string Link::Get() const
{
	std::string s;
	
	std::string tmp_obj = object;
	if(object.empty()) tmp_obj = link;
	
	s += "<A href = \"" + link + "\"";
	if(!target.empty()) s += " target=\"" + target + "\"";
	s += ">" + tmp_obj + "</A>";
	
	return GetAlign(s);
}
	
Link::Link(std::string lnk, std::string obj, Align pos, std::string trg):
			link(lnk), object(obj), Horizontal(pos), target(trg) {}
	
/*	Link(std::string lnk = "", std::string obj = "", Align pos = DEFAULT):
			link(lnk), object(obj), Horizontal(pos) {}
*/	
Link::Link(std::string lnk, const Item& obj, Align pos):
			link(lnk), Horizontal(pos) 
{
	object = obj.Get();
}
	
std::string LBreak::Get() const
{
	return "<BR>";
}


std::string Header::Get() const 
{
	std::stringstream sz;
	sz << size;
	return GetAlign("<H" + sz.str() + ">" + value + "</H" + sz.str() + ">");
}
	
Header::Header(std::string str, int sz, Align pos):
			value(str), Horizontal(pos), size(sz) {}

}
