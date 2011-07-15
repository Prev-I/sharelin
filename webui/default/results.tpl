#def reload_query srshow%3fid%3d$id
#def reload_period $srshow_reload
#def reload_var srshow_reload

#include header.tpl
#include searchform.tpl

<h2 align=center>Search results</h2>
<div align = center>Name: <b>$dn</b>
#if $min
	&nbsp;&nbsp;&nbsp;Min: <b>$min</b>
#endif
#if $max
	&nbsp;&nbsp;&nbsp;Max: <b>$max</b>
#endif
	<br>
#if $extensions
	File types: <b>$extensions</b>
#endif
<br>	<br>
	<div align = center><a href = /srshow?id=$id>refresh</a></div>
	<br>
#foreach page_number
	#if $page_number = $page_current
		<b>$page_number</b>&ensp;
	#else 
		<a href = /srshow?id=$id&p=$page_number>$page_number</a>&ensp;
	#endif 

#next
	<br>
<table align = center border=0 cellpadding=3 cellspacing=0 >
	<tr>
		<td></td>
		<td><b><a href=/srshow?id=$id&sort=sres&sortby=name>Name</a></b></td>
		<td width=10></td>
		
		<td align=right><b><a href=/srshow?id=$id&sort=sres&sortby=size>Size</a></b></td>
		<td width=10></td>
		
		<td align=right><b><a href=/srshow?id=$id&sort=sres&sortby=sources>Sources</a></b></td>
	</tr>
#foreach type name size sources
	#include fancydark.tpl
	<tr bgcolor = "$color">
		<td><img src="/img/ext-$type.png"></td>
		<td>$name</td>
		<td width=10></td>
		
		<td align=right>$size</td>
		<td width=10></td>
		
		<td align=right>$sources</td>
	</tr>
#next
</table>
<br><br>
#foreach page_number
	#if $page_number = $page_current
		<b>$page_number</b>&ensp;
	#else 
		<a href = /srshow?id=$id&p=$page_number>$page_number</a>&ensp;
	#endif 

#next
<br><br>
#include footer.tpl

