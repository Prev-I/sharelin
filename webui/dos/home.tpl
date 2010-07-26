<h2 align=center>$full_name</h2>
<br>
#include linkform.tpl
	<br>
#if $version
	<table cellspacing = 5 cellpadding = 0 border = 0 align = center>
	<tr>
	<td><div align = center><b>New version available: <a href=$vlink>$version</a></b></div><br>$vcomments</td>
	</tr>
	</table>
#endif
<h3>Status<br>======</h3>
	<div style = "margin-left:15;">

	<table cellspacing = 0 cellpadding = 0 border = 0>
		<tr><td>Downloads</td> <td>&nbsp;&nbsp;</td> <td><b>$total_downloads</b></td></tr>
		<tr><td>Uploads</td> <td>&nbsp;&nbsp;</td> <td><b>$total_uploads</b></td></tr>
		<tr><td>Searches</td> <td>&nbsp;&nbsp;</td> <td><b>$total_searches</b></td></tr>
		<tr><td>Average bw in</td> <td>&nbsp;&nbsp;</td> <td><b>$hr_avr_bw_in ps</b></td></tr>
		<tr><td>Average bw out</td> <td>&nbsp;&nbsp;</td> <td><b>$hr_avr_bw_out ps</b></td></tr>
	</table>
</div>
	<br>
	<h3>Neighbors<br>=========</h3>
	<div style = "margin-left:15;">
	<table cellspacing = 0 cellpadding = 3 border = 0>
#fancy dark
#foreach
	<tr bgcolor = "$FANCY">
	<td>$num</td>
	<td width=10></td>

	<td>$address</td>
	<td width=10></td>

	<td>$status</td>
	</tr>
#endfor	

	</table>
</div>

<br><br><a href = /kill>&gt;&gt;&gt; kill core &lt;&lt;&lt;</a>
	

