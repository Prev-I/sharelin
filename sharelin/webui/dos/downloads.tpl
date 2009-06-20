<table cellspacing=0 cellpadding = 0 border=0><tr><td>

<h2>Downloads ($total_downloads)<br>=============</h2>
#if $total_downloads
	#if $expanded
		<div align = center> <a href = "/dl?expand=0">(collapse)</a></div>
	#else
		<div align = center> <a href = "/dl?expand=1">(expand)</a></div>
	#endif
	<br>
	<div style = "margin-left:15;">
		
	<table width=100% border=0 cellpadding=3 cellspacing=0 >
	#fancy dark
	<tr>
		<td></td>
		<td align = left><b>Name</b></td>
		<td width=10></td>
			<td align=right><b>Size</b></td>
			
		<td width=10></td>
		<td align=right><b>Done %</b></td>
		
		<td width=10></td>
		<td align=center><b>Rate</b></td>
		<td width=10></td>
	
		<td align=right><b>Sources</b></td>

	</tr>

	#foreach
		#if $expanded_download
			#fancy dark
		#endif
		<tr bgcolor = "$FANCY">
			<td>
				[<a href="/dl?del=$download_id">X</a>]&nbsp;
				#if $dl_paused
					[<a href="/dl?resume=$download_id">R</a>]
				#else
					[<a href="/dl?stop=$download_id">P</a>]
				#endif
			</td>
		
			<td align = left><a href = "/dl?info=$download_id">$download_name</a></td>
			<td width=10></td>

			<td align=right>$download_size</td>
			<td width=10></td>

			<td align=right><b>$progress</b></td>
			<td width=10></td>

			<td align=right>$download_rate</td>
			<td width=10></td>

			<td align=right>$sources</td>
		</tr>

		#if $downloaders
			<tr>
				<td></td>
				<td>$downloaders</td>
			</tr>
		#endif
	#endfor
	</table>
	<br>
	</div>
#endif

<h2>Recently downloaded<br>===================</h2>
#fancy dark
	<div style = "margin-left:15;">
<table border = 0 cellpadding = 3 cellspacing = 0>
#foreach
	<tr bgcolor = $FANCY>
		<td align = left valign = middle>
			<a href = "/incoming/$recently_name">$recently_name</a>
			<br>
			&nbsp;&nbsp;&nbsp;
			<b>$recently_size</b>
		</td>
	</tr>
#endfor
</table>
</div>
</td></tr></table>

