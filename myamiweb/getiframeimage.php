<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require_once "inc/leginon.inc";
?>
<html>
<head>
</head>
<?php
$template = ($_GET['tmpl'] ?? null);
$preset = ($_GET['preset'] ?? null);
$session = ($_GET['session'] ?? null);
$id= ($_GET['id'] ?? null);
$size=($_GET['s'] ?? null);
$quality=($_GET['t'] ?? null);
$minpix=($_GET['np'] ?? null);
$maxpix=($_GET['xp'] ?? null);
$src = ($template) ?
	"$template?preset=$preset&session=$session&id=$id&t=$quality&s=$size&np=$minpix&xp=$maxpix&sb=1" :
	"img/empty.gif"	
;
?>

<body leftmargin="0" topmargin="0" bottommargin="0" marginwidth="0" marginheight="0" >
<img id=imgmv name=newimgmv src="<?php echo $src; ?>">
</body>
</html>

