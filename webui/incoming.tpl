
<h2 align = center>Incoming files ($total_files)</h2>
#fancy dark
<table align = center border = 0 cellpadding = 3 cellspacing = 0>
#foreach
<tr bgcolor = $FANCY>
<td valign = middle><a href = "/incoming?del=$name"><img border = 0 src="/webui/img/remove-file.png"></a></td>
<td width = 2></td>
<td valign = middle>
#if $type = unknown
	<img src="/webui/img/ext-unknown.png">
#endif

#if $type = video
	<img src="/webui/img/ext-video.png">
#endif

#if $type = audio
	<img src="/webui/img/ext-sound.png">
#endif

#if $type = virus
	<img src="/webui/img/ext-exe.png">
#endif

#if $type = iso
	<img src="/webui/img/ext-iso.png">
#endif

#if $type = archive
	<img src="/webui/img/ext-archive.png">
#endif
</td><td align = left valign = middle>
<a href = "/incoming/$name">$name</a><br>
&nbsp;&nbsp;&nbsp;<b>$size</b>

</td></tr>
#endfor
</table>
<!--<table align=center border=0 cellpadding=3 cellspacing=0 >
#fancy dark
<tr bgcolor = "$FANCY">
	<td></td>
	<td align = left><b>Name</b></td>
	<td width=10></td>
	<td align=right><b>Size</b></td>
</tr>
#foreach
<tr bgcolor = "$FANCY">
	<td><a href = "/incoming?del=$name"><img src="/webui/img/remove-file.png"></a></td>
	<td align = left valign=middle> 
		<a href = "/incoming/$name">$name</a>
	</td>
	<td width=10></td>
	<td align=right valign=middle>$size</td>
</tr>
#endfor
</table>

-->