<html>
	<head>
		<title>Sharelin</title>
		<style type="text/css">
body {
	overflow-y:scroll;
	background: #000000;
	color: yellow;
	font-family: "fixed";
} 
a
{
	text-decoration: none;
	color: yellow;
}
a:active
{
	text-decoration: none;
	color: yellow;
}
a:visited
{
	text-decoration: none;
	color: yellow;
}

a:hover
{
	text-decoration: none;
	color: yellow;
}

table {font-size:12px;}

.texta {
	font-size: 12px;
	color: yellow;
	background-color: black;
	border: 1px solid yellow;
}

.button {
	font: bold;
	border: 1px solid yellow;
	background-color: black;
	color: yellow;
}

.tinyform {
	margin: 0px; padding: 0px;
}

		</style>
	</head>
	<body>
	<table cellspacing = 0 cellpadding = 0>
		<tr><td valign = top>
		#include menu.tpl
		</td>
		<td width = 30></td>
		<td>
		<iframe name = "status" frameborder = 0 width=100% height=20 align="center"> </iframe>		
		<br>
		<table cellspacing=0 cellpadding=0 border = 0>
			<tr>
				<td valign = top>
					$content
				</td>
			</tr>
		</table>	
		<br>
		<div align = right><img src="/webui/dos/cursor.gif"></div>
		</td></tr></table>
	</body>
</html> 
