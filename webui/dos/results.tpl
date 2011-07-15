#def reload_query srshow%3fid%3d$id
#def reload_period $srshow_reload
#def reload_var srshow_reload

#include header.tpl
#include searchform.tpl

<h2>Search results<br>====================</h2>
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
#foreach pagen
	#if $pagen = $page_cur
		<b>$pagen</b>&ensp;
	#else 
		<a href = /srshow?id=$id&p=$pagen_number>$pagen</a>&ensp;
	#endif 

#next
<br>
<div style = "margin-left:15;">
<table align = center border=0 cellpadding=3 cellspacing=0 >
	<tr>
		<td><b><a href=/srshow?id=$id&sort=sres&sortby=name>Name</a></b></td>
		<td width=10></td>
		
		<td align=right><b><a href=/srshow?id=$id&sort=sres&sortby=size>Size</a></b></td>
		<td width=10></td>
		
		<td align=right><b><a href=/srshow?id=$id&sort=sres&sortby=sources>Sources</a></b></td>
	</tr>
#foreach type name size sources
	<tr>
		<td>$name</td>
		<td width=10></td>
		
		<td align=right><nobr>$size</nobr></td>
		<td width=10></td>
		
		<td align=right>$sources</td>
	</tr>
#next
</table>
#foreach pagen
	#if $pagen = $page_cur
		<b>$pagen</b>&ensp;
	#else 
		<a href = /srshow?id=$id&p=$page_number>$pagen</a>&ensp;
	#endif 

#next
</div>
<br><br>

#include footer.tpl

