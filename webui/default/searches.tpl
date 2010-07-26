#include searchform.tpl
#if $total_searches
<div align = center>
<h2 align=center>Searches ($total_searches)</h2>
<table border=0 cellpadding=3 cellspacing=0 >
	<tr>
		<td></td>
		<td><b>Criteria</b></td>
		<td width=10></td>
		
		<td align=right><b>Results</b></td>
	</tr>
#fancy dark	
#foreach
	<tr bgcolor = "$FANCY">
		<td>
			<a href="/srch?del=$id"><img border = 0 title="Remove search" src=/webui/default/img/delete16.png></a>
			&nbsp;&nbsp;
			#if $active
				<a href="/srch?stop=$id"><img border = 0 title="Stop search" src=/webui/default/img/stop16.png></a>
			#else
				<a href="/srch?resume=$id"><img border = 0 title="Resume search" src=/webui/default/img/resume16.png></a>
			#endif
		</td>
		#if $endless = 0
			<td><a href="/srch?show=$id">$criteria</a>
			
#if $extensions != 0
			<br><b>$extensions</b>
#endif
			</td>
		#else
			<td><a href="/srch?show=$id"><i>$criteria</i></a>
#if $extensions != 0
			<br><b>$extensions</b>
#endif
			</td>
		#endif
		<td width=10></td>
		
		<td align=right>$hits</td>

	</tr>
#endfor
</table>
</div>
#endif
