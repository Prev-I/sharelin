<h2 align=center>Search results</h2>
<div align = center>Name: <b>$dn</b>
#if $endless
	<b>(endless)</b>
#endif
#if $min
	&nbsp;&nbsp;&nbsp;Min: <b>$min</b>
#endif
#if $max
	&nbsp;&nbsp;&nbsp;Max: <b>$max</b>
#endif

<table align = center border=0 cellpadding=3 cellspacing=0 >
	<tr>
		<td></td>
		<td><b>Name</b></td>
		<td width=10></td>
		
		<td align=right><b>Size</b></td>
		<td width=10></td>
		
		<td align=right><b>Sources</b></td>
	</tr>
#fancy dark	
#foreach
	<tr bgcolor = "$FANCY">
		<td><img src="/webui/default/img/ext-$type.png"></td>
		<td>$name</td>
		<td width=10></td>
		
		<td align=right>$size</td>
		<td width=10></td>
		
		<td align=right>$sources</td>
	</tr>
#endfor
</table>
<br><br>
