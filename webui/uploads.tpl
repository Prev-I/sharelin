
<h2 align = center>Uploads ($total_uploads)</h2>
<h3 align = center>Active</h3>
<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark
<tr bgcolor = "$FANCY">
	<td align = left><b>File</b></td>
	<td width=10></td>

	<td align=right><b>Uploaded</b></td>
	<td width=10></td>

	<td align=right><b>Rate</b></td>
	<td width=10></td>

	<td align=left><b>address</b></td>
	<td width=10></td>

	<td align=left><b>Nick</b></td>
</tr>

#foreach
<tr bgcolor = "$FANCY">
	<td align = left>$a_name</td>
	<td width=10></td>

	<td align=right><nobr>$a_size</nobr></td>
	<td width=10></td>

	<td align=right>$a_rate KBps</td>
	<td width=10></td>

	<td align=left>$a_address</td>
	<td width=10></td>

	<td align=left>$a_nick</td>
</tr>
#endfor
</table>

<h3 align = center>Queued</h3>
<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark
<tr bgcolor = "$FANCY">
	<td align = left><b>File</b></td>
	<td width=10></td>

	<td align=left><b>address</b></td>
	<td width=10></td>

	<td align=left><b>Nick</b></td>
</tr>

#foreach
<tr bgcolor = "$FANCY">
	<td align = left>$q_name</td>
	<td width=10></td>

	<td align=left>$q_address</td>
	<td width=10></td>

	<td align=left>$q_nick</td>
</tr>
#endfor
</table>

<h2 align = center>History ($total_history  uploaded, $total_size)</h2>
<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark
<tr bgcolor = "$FANCY">
	<td align = left><b>File</b></td>
	<td width=10></td>

	<td align = right><b>Uploaded</b></td>
	<td width=10></td>

	<td align=left><b>Address</b></td>
	<td width=10></td>

	<td align=left><b>Nick</b></td>
</tr>

#foreach
<tr bgcolor = "$FANCY">
	<td align = left>$h_name</td>
	<td width=10></td>

	<td align = right>$h_size</td>
	<td width=10></td>

	<td align=left>$h_address</td>
	<td width=10></td>

	<td align=left>$h_nick</td>
</tr>
#endfor
</table>

<br>
