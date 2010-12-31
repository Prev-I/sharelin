
<script language="javascript"> 
function ShowPrefs(link) 
{
	if(typeof ShowPrefs.shown == 'undefined')
	{
		ShowPrefs.shown = false;
	}

	var elPrefs = document.getElementById("prefs");

	ShowPrefs.shown = !ShowPrefs.shown;
	if(ShowPrefs.shown) 
	{
		elPrefs.style.display = "block";
		link.innerHTML = "&gt;"
	}
	else 
	{
		elPrefs.style.display = "none";
		link.innerHTML = "&lt;"
	}
} 
</script>

<div align = right>
<a id = "aPagePrefs" style="font-size: 12px; text-decoration: none;" href="#" 
onclick="javascript: ShowPrefs(this); return false">&lt;</a> 
</div>

#def prefix
#if $query = dlinfo
	#def prefix id=$id&
#endif
#if $query = srshow
	#def prefix id=$id&
#endif

<div id="prefs" style ="width=auto; height=230px;  margin-top:0px; display: none">
Reload every &nbsp;

#if $webui_reload = 0
<b>
#endif
<a href = "?$prefix pgreload=0">off</a>
#if $webui_reload = 0
</b>
#endif
&nbsp;

#if $webui_reload = 5
<b>
#endif
<a href = "?$prefix pgreload=5">5s</a>
#if $webui_reload = 5
</b>
#endif
&nbsp;

#if $webui_reload = 30
<b>
#endif
<a href = "?$prefix pgreload=30">30s</a>
#if $webui_reload = 30
</b>
#endif
&nbsp;

#if $webui_reload = 60
<b>
#endif
<a href = "?$prefix pgreload=60">1m</a>
#if $webui_reload = 60
</b>
#endif
&nbsp;

#if $webui_reload = 300
<b>
#endif
<a href = "?$prefix pgreload=300">5m</a>
#if $webui_reload = 300
</b>
#endif
&nbsp;

#if $webui_reload = 1800
<b>
#endif
<a href = "?$prefix pgreload=1800">30m</a>
#if $webui_reload = 1800
</b>
#endif
&nbsp;

#if $webui_reload = 3600
<b>
#endif
<a href = "?$prefix pgreload=3600">1h</a>
#if $webui_reload = 3600
</b>
#endif

</div>

