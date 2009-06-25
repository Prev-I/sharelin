<h2 align = left>Download details<br>
================
</h2>
	<div style = "margin-left:15;">

<table cellspacing = 0 cellpadding = 0 border = 0>
	<tr><td>ID</td> <td>&nbsp;&nbsp;</td> <td><b>$id</b></td></tr>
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
<br>
	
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
		Empty (.), not verified (&#x2591;), valid(&#x2588;), active(A), mixed(&#x2592;), invalid(X)
	<br>
<br>
</div>