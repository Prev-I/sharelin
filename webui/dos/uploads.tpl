<table cellspacing = 0 cellpadding = 0 border = 0><tr><td>
<h2>Uploads ($total_uploads)<br>==============</h2>
#if $total_uploads
	<div style = "margin-left:15;">

	<h3>Active<br>======</h3>
	<table width = 100% border=0 cellpadding=3 cellspacing=0>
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

	<h3>Queued<br>======</h3>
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
	</div>
	<br>
#endif

<h2>History ($total_history)<br>================</h2>
#if $total_history
	<div style = "margin-left:15;">
	Total sent: <b>$total_size</b><br><br>
	<table border=0 cellpadding=3 cellspacing=0 >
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
	</div>
#endif
</td></tr></table>
<br>
