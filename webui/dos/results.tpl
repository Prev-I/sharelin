<h2>Search results<br>====================</h2>
<div align = center>Name: <b>$dn</b>
#if $min
	&nbsp;&nbsp;&nbsp;Min: <b>$min</b>
#endif
#if $max
	&nbsp;&nbsp;&nbsp;Max: <b>$max</b>
#endif
	
<div style = "margin-left:15;">
<table align = center border=0 cellpadding=3 cellspacing=0 >
	<tr>
		<td><b>Name</b></td>
		<td width=10></td>
		
		<td align=right><b>Size</b></td>
		<td width=10></td>
		
		<td align=right><b>Sources</b></td>
	</tr>
#fancy dark	
#foreach
	<tr bgcolor = "$FANCY">
		<td>$name</td>
		<td width=10></td>
		
		<td align=right>$size</td>
		<td width=10></td>
		
		<td align=right>$sources</td>
	</tr>
#endfor
</table>
</div>
<br><br>