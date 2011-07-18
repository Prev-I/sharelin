#def reload_query share
#def reload_period $share_reload
#def reload_var share_reload

#include header.tpl

<h2 align = center>Local share ($page_container_size  files)</h2>
<div align = center>
<a href = "/sync" target = "status">sync</a>
<br><br>
#foreach page_number
	#if $page_number = $page_current
		<b>$page_number</b>&nbsp;
	#else 
		<a href = /share?p=$page_number>$page_number</a>&nbsp;
	#endif 

#next
</div>
<br>
<table align = center border = 0 cellpadding = 3 cellspacing = 0>
	<tr>
		<td align = left><b><a href = "/share?sort=sfl&sortby=name">Name</a></b></td>
		<td width=10></td>
		<td align = right><b><a href = "/share?sort=sfl&sortby=requests">Requests</a></b></td>
		<td width=10></td>
		<td align = right><b><a href = "/share?sort=sfl&sortby=hits">Hits</a></b></td>
	</tr>
#foreach type name path size requests hits
	<tr>
		<td align = left valign = middle>$name&nbsp;&nbsp;&nbsp;(
#if $size = 0 B
	not scanned yet
#else
	<b>$size</b>
#endif
	)
</td>
		<td width=10></td>
		<td align = right>$requests</td>
		<td width=10></td>
		<td align = right>$hits</td>
	</tr>
#next
</table>
<br>
<div align = center>
#foreach page_number
	#if $page_number = $page_current
		<b>$page_number</b>&nbsp;
	#else 
		<a href = /share?p=$page_number>$page_number</a>&nbsp;
	#endif 

#next
</div>

#include footer.tpl

