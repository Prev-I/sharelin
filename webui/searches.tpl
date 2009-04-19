<h2 align=center>Searches ($total_searches)</h2>
<table width=100% border=0 cellpadding=3 cellspacing=0 >
#fancy dark	
	<tr bgcolor = "$FANCY">
		<td><b>Criteria</b></td>
		<td width=10></td>
		
		<td align=right><b>Results</b></td>
		<td width=10></td>
		
		<td align=center><b>Activity</b></td>
		<td width=10></td>
		
		<td align=center><b>Commands</b></td>
	</tr>
#foreach
	<tr bgcolor = "$FANCY">
		<td><a href="/srch?show=$id">$criteria</a></td>
		<td width=10></td>
		
		<td align=right>$hits</td>
		<td width=10></td>
#if $active
		<td align=center>Active</td>
#else
		<td align=center>Stopped</td>
#endif
		<td width=10></td>

		<td align=center>
#if $active
		<a href="/srch?stop=$id">stop</a>
#else
		<a href="/srch?resume=$id">resume</a>
#endif
		&nbsp;&nbsp;
	<a href="/srch?del=$id">remove</a>

		</td>
	</tr>
#endfor
</table>
