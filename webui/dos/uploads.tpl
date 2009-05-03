<table cellspacing = 0 cellpadding = 0 border = 0><tr><td>
<h2>Uploads ($total_uploads)<br>==============</h2>
#if $total_uploads
	<h3 align = center>Active</h3>
	<table width = 100% align = center border=0 cellpadding=3 cellspacing=0>
	<tr>
		<td><b>Name</b></td>
		<td></td>
		<td align = right><b>Rate</b></td>
		<td></td>
		<td align = right><b>Sent</b></td>
		<td></td>
		<td align = left><b>To</b></td>
	</tr>
	
	#fancy dark
	
	#foreach
		<tr bgcolor = "$FANCY">
			<td align = left>$a_name</td>
			<td width = 10></td>
	
			<td align = right>$a_rate KBps</td>
			<td width = 10></td>

			<td align = right>$a_size</td>
			<td width = 10></td>
			<td align = left><b>$a_nick</b> ($a_address)</td>
		</tr>
	#endfor
	</table>

	<h3 align = center>Queued</h3>
	<table width=100% border=0 cellpadding=3 cellspacing=0 >

	#fancy dark

	#foreach
		<tr bgcolor = "$FANCY">
			<td><img src="/webui/default/img/ext-$a_type.png"></td>
			<td align = left>$q_name</td>
			<td width = 10></td>
			<td align = left><b>$q_nick</b>($q_address)</td>
		</tr>
	#endfor
	</table>

	<br>
#endif

<h2 align = center>History ($total_history)</h2>
#if $total_history
	<div align = center>Total sent: <b>$total_size</b></div>
	<table align = center border=0 cellpadding=3 cellspacing=0 >
	<tr>
		<td><b>Name</b></td>
		<td></td>
		<td align = right><b>Uploaded</b></td>
		<td></td>
		<td align = left><b>To</b></td>
	</tr>

	#fancy dark

	#foreach
		<tr bgcolor = "$FANCY">
			<td align = left>$h_name</td>
			<td width = 10></td>

			<td align = right>$h_size</td>
			<td width = 10></td>

			<td align = left><b>$h_nick</b> ($h_address)</td>
		</tr>
	#endfor
	</table>
#endif
</td></tr></table>
<br>
