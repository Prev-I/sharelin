<h2 align = center>Download ID $id  details</h2>
<table align = center cellspacing = 0 cellpadding = 0 border = 0>
	<tr><td>File name</td> <td>&nbsp;&nbsp;</td> <td><b>$name</b></td></tr>
	<tr><td>Size</td> <td>&nbsp;&nbsp;</td> <td><b>$size ($hrsize)</b></td></tr>
	<tr><td>Progress</td> <td>&nbsp;&nbsp;</td> <td><b>$progress %</b></td></tr>
	<tr><td>Downloaders</td> <td>&nbsp;&nbsp;</td> <td><b>$downloaders</b></td></tr>
	<tr><td>Rate</td> <td>&nbsp;&nbsp;</td> <td><b>$rate ps</b></td></tr>
	<tr><td>SHA1</td> <td>&nbsp;&nbsp;</td> <td><b>$sha1</b></td></tr>
	<tr><td>TTR</td> <td>&nbsp;&nbsp;</td> <td><b>$ttr</b></td></tr>
	<tr><td>BP</td> <td>&nbsp;&nbsp;</td> <td><b>$bp</b></td></tr>
	<tr><td>ED2K</td> <td>&nbsp;&nbsp;</td> <td><b>$ed2k</b></td></tr>
	<tr><td>MD5</td> <td>&nbsp;&nbsp;</td> <td><b>$md5</b></td></tr>
	<tr><td>Chunk size</td> <td>&nbsp;&nbsp;</td> <td><b>$chunk_size</b></td></tr>
#if $tiger_min
	<tr><td>TigerTree</td> <td>&nbsp;&nbsp;</td> <td><b>available (min chunk: $tiger_min)</b></td></tr>
#else
	<tr><td>TigerTree</td> <td>&nbsp;&nbsp;</td> <td><b>n/a</b></td></tr>
#endif

</table>
	
<table cellspacing = 1 cellpadding = 0 border = 0 align = center>
#foreach
	<tr>
		<td align = right><b>$offset</b></td>
		<td width = 10></td>
		$map_row
	</tr>
	#endfor
</table>
	
	<br>
	<div align = center>
	<span style = "color: #DDDDDD;"><b>empty</b></span>, 
	<span style = "color: #9999FF;"><b>not verified</b></span>, 
	<span style = "color: #0000FF;"><b>valid</b></span>, 
	<span style = "color: #33DD55;"><b>active</b></span>, 
	<span style = "color: #333366;"><b>mixed</b></span>, 
	<span style = "color: #000000;"><b>invalid</b></span>	
	</div>
	<br>
<br>

