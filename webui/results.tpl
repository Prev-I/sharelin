<h2 align=center>Search results</h2>
<table align = center border=0 cellpadding=3 cellspacing=0 >
#fancy dark	
	<tr bgcolor = "$FANCY">
		<td><b>Name</b></td>
		<td width=10></td>
		
		<td align=right><b>Size</b></td>
		<td width=10></td>
		
		<td align=right><b>Sources</b></td>
	</tr>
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
