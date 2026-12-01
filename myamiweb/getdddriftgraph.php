<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

$aligned_imgid=($_GET['id'] ?? null);
$size = ($_GET['s'] ?? null) ?: 255;
$sessionid = ($_GET['expId'] ?? null);
$filename = '';
?>
<html>
<head>
<title>
MAP: <?php echo $filename; ?>
</title>
<body>
<img src="dddriftgraph.php?id=<?php echo $aligned_imgid?>&expId=<?php echo $sessionid?>&s=<?php echo $size?>">
</body>
</html>
