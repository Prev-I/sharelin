
<h2 align = center>Downloads ($total_downloads)</h2>
	<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark
<tr bgcolor = "$FANCY">
	<td align = left><b>Name</b></td>
	<td width=10></td>

	<td align=right><b>Size</b></td>
	<td width=10></td>

	<td align=right><b>Sources</b></td>
	<td width=10></td>

	<td align=center><b>Rate</b></td>
	<td width=10></td>

	<td align=right><b>Progress</b></td>
	<td width=10></td>

	<td align=center><b>Commands</b></td>
</tr>

#foreach
<tr bgcolor = "$FANCY">
	<td align = left><a href = "/dl?info=$download_id">$download_name</a></td>
	<td width=10></td>

	<td align=right>$download_size</td>
	<td width=10></td>

	<td align=right>$sources</td>
	<td width=10></td>

	<td align=center>$download_rate</td>
	<td width=10></td>

	<td align=right>$progress</td>
	<td width=10></td>
	<td align=center>
	<a href="/dl?del=$download_id">delete</a>
	&nbsp;&nbsp;
#if $dl_paused
	<a href="/dl?resume=$download_id">resume</a>
#else
	<a href="/dl?stop=$download_id">pause</a>
#endif
</td>
</tr>
#endfor
</table>
<br>

<h2 align = center>Downloaders ($total_downloaders)</h2>
	<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark		
<tr bgcolor = "$FANCY">
	<td align = center><b>Address</b></td>
	<td width=10></td>

	<td align=center><b>Task</b></td>
	<td width=10></td>

	<td align=center><b>Rate</b></td>
</tr>
#foreach
<tr bgcolor = "$FANCY">
	<td align = center>$address</td>
	<td width=10></td>

	<td align=center>$task</td>
	<td width=10></td>

	<td align=center>$downloader_rate</td>
</tr>
#endfor
	</table>
<br>

<h2 align=center>Recently downloaded</h2>
<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark
<tr bgcolor = "$FANCY">
	<td><align = left><b>Name</b></td>
	<td width=10></td>
	<td align=right><b>Size</b></td>
</tr>
#foreach
<tr bgcolor = "$FANCY">
	<td><align = left>$recently_name</td>
	<td width=10></td>
	<td align=right>$recently_size</td>
</tr>
#endfor
</table>

</table>