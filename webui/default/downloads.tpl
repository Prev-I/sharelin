<table align = center cellspacing=0 cellpadding = 0 border=0><tr><td>

<h2 align = center>Downloads ($total_downloads)</h2>
#if $total_downloads
	#if $expanded_download=yes
		<div align = center><a href = "/dl?expand=no">collapse</a></div>
	#else
		<div align = center><a href = "/dl?expand=yes">expand</a></div>
	#endif
		
	<table width=100% border=0 cellpadding=3 cellspacing=0 >
	#fancy dark
	<tr bgcolor = "#FFFFFF">
		<td></td>
		<td align = left><b><a href=/dl?sort=adl&sortby=name>Name</a></b></td>

		<td width=10></td>
		<td align=right><b><a href=/dl?sort=adl&sortby=size>Size</a></b></td>
			
		<td width=10></td>
		<td align=right><b><a href=/dl?sort=adl&sortby=done>Done %</a></b></td>
		
		<td width=10></td>
		<td align=center><b><a href=/dl?sort=adl&sortby=rate>Rate</a></b></td>
		<td width=10></td>
	
		<td align=right><b><a href=/dl?sort=adl&sortby=sources>Sources</a></b></td>

	</tr>

	#foreach
		#if $expanded_download=yes
			#fancy dark
		#endif
		<tr bgcolor = "$FANCY">
			<td>
				<a href="/dl?del=$download_id"><img border = 0 title="Remove download" src=/webui/default/img/delete16.png></a>	&nbsp;&nbsp;
				#if $dl_paused
					<a href="/dl?resume=$download_id"><img border = 0 title="Resume download" src=/webui/default/img/resume16.png></a>
				#else
					<a href="/dl?stop=$download_id"><img border = 0 title="Pause download" src=/webui/default/img/stop16.png></a>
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

			<td align=right>$active_sources  ($sources)</td>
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
#endif

<h2 align=center>Recently downloaded</h2>
#fancy dark
<table align = center border = 0 cellpadding = 3 cellspacing = 0>
#foreach
	<tr bgcolor = $FANCY>
		<td valign = middle> <img src="/webui/default/img/ext-$recently_type.png"></td>
		<td align = left valign = middle>
			<a href = "/incoming/$recently_name">$recently_name</a>
			<br>
			&nbsp;&nbsp;&nbsp;
			<b>$recently_size</b>
		</td>
	</tr>
#endfor
</table>

</td></tr></table>

