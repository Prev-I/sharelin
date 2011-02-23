^[blue bold]Neighbors^[]
#foreach num address connection_status

#if $connection_status = connected
$num. ^[cyan]$address^[]	^[bold]$connection_status^[]
#else
$num. ^[cyan]$address^[] 	$connection_status
#endif 
#next	
