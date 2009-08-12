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
#if $tiger_min
	<tr><td>TigerTree</td> <td>&nbsp;&nbsp;</td> <td><b>available (min chunk: $tiger_min)</b></td></tr>
#else
	<tr><td>TigerTree</td> <td>&nbsp;&nbsp;</td> <td><b>n/a</b></td></tr>
#endif

</table>
<br>
<div align = center><b>File map</b></div><br>
<table cellspacing = 0 cellpadding = 0 border = 1 align = center width = 50% height = 25><tr>
#foreach
<td bgcolor = 

#if $chunk_status = empty 
	"black"
#endif

#if $chunk_status = full
	"#999999"
#endif

#if $chunk_status = valid
	"yellow"
#endif

#if $chunk_status = invalid
	"red"
#endif

#if $chunk_status = active
	"white"
#endif

#if $chunk_status = mixed
	"#333366"
#endif

#if $chunk_status = 0
	"#FFFFFF"
#endif

width = $chunk_size%></td>
#endfor
</tr>
</table>
<br><br>
<div align = center><b>Fragmentation</b><br>(number of fragments followed by percent of file space)</div>
<table align = center width = 50% cellspacing = 0 cellpadding=0><tr><td>
Valid: $parts_valid  ($parts_valid_p%)<br>
<table width = $parts_valid_p% cellspacing = 0 cellpadding = 0><tr><td width = 100% height = 2 bgcolor="yellow"></td> </tr></table>
Not verified: $parts_full  ($parts_full_p%)<br>
<table width = $parts_full_p% cellspacing = 0 cellpadding = 0><tr><td width = 100% height = 2 bgcolor="#999999"></td> </tr></table>
Empty: $parts_empty  ($parts_empty_p%)<br>
<table width = $parts_empty_p% cellspacing = 0 cellpadding = 0><tr><td width = 100% height = 2 bgcolor="black"></td> </tr></table>
Active: $parts_active  ($parts_active_p%)<br>
<table width = $parts_active_p% cellspacing = 0 cellpadding = 0><tr><td width = 100% height = 2 bgcolor="white"></td> </tr></table>
Invalid: $parts_invalid  ($parts_invalid_p%)<br>
<table width = $parts_invalid_p% cellspacing = 0 cellpadding = 0><tr><td width = 100% height = 2 bgcolor="red"></td> </tr></table>
</td></tr></table>

	
</div>
