#if $version
	New version available: $version

#endif
Downloads: $total_downloads
Uploads: $total_uploads
Searches: $total_searches
Average bw in: $hr_avr_bw_in ps
Average bw out: $hr_avr_bw_out ps
Firewalled: $firewalled

Neighbors
=========

#foreach num address status
$num. $address ($status)
#next	
