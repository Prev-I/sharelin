
<h2 align = center>Incoming files ($total_files)</h2>
#fancy dark
<table align = center border = 0 cellpadding = 3 cellspacing = 0>
#foreach
	#if $type != tmp
		<tr bgcolor = $FANCY>
			<td valign = middle><a href = "/incoming?del=$name" onclick="return confirm('The file will be deleted from the disk. Continue?')">
				<img border = 0 title="Delete file" src="/webui/default/img/remove-file.png">
			</a></td>
			<td width = 2></td>
		
			<td valign = middle><img src="/webui/default/img/ext-$type.png"></td>
			<td align = left valign = middle><a href = "/incoming/$name">$name</a><br>&nbsp;&nbsp;&nbsp;<b>$size</b></td>
		</tr>
	#endif
#endfor
</table>

