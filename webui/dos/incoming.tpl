
<h2 align = center>Incoming files ($total_files)</h2>
#fancy dark
<table align = center border = 0 cellpadding = 3 cellspacing = 0>
#foreach
	#if $type != tmp
		<tr bgcolor = $FANCY>
			<td valign = middle>[<a href = "/incoming?del=$name">X</a>]</td>
			<td width = 2></td>
		
			<td align = left valign = middle><a href = "/incoming/$name">$name  ($size)</a></td>
		</tr>
	#endif
#endfor
</table>

