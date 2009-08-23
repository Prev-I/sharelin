#include searchform.tpl
#if $total_searches
<h2>Searches ($total_searches)<br>=============</h2>
	<div style = "margin-left:15;">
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
			[<a href="/srch?del=$id">X</a>]&nbsp;
			#if $active
				[<a href="/srch?stop=$id">P</a>]
			#else
				[<a href="/srch?resume=$id">R</a>]
			#endif
		</td>

		<td><a href="/srch?show=$id">$criteria</a></td>
		<td width=10></td>
		
		<td align=right>$hits</td>

	</tr>
#endfor
</table>
</div>
#endif
