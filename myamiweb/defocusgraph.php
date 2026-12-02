<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require_once "inc/leginon.inc";
require_once "inc/graph.inc";

$defaultId=4963;
$defaultpreset='en';
$histogram=(($_GET['hg'] ?? null)==1) ? true : false;
$sessionId=($_GET['Id'] ?? null) ?: $defaultId;
$preset=($_GET['preset'] ?? null) ?: $defaultpreset;
$viewdata=(($_GET['vdata'] ?? null)==1) ? true : false;
$viewsql=($_GET['vs'] ?? null);
$width=($_GET['w'] ?? null);
$height=($_GET['h'] ?? null);

$stats=false;
$defocusdata=$leginondata->getDefocus($sessionId, $preset, $stats);

if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}

$dbemgraph= new dbemgraph($defocusdata, 'unix_timestamp', 'defocus');
$dbemgraph->title="defocus for preset $preset";
$dbemgraph->yaxistitle="defocus (um)";

if ($viewdata) {
	$dbemgraph->dumpData(array('timestamp', 'defocus'));
}
if ($histogram) {
	$dbemgraph->histogram=true;
}

$dbemgraph->scaley(1e-6);
$dbemgraph->dim($width,$height);
$dbemgraph->graph();

?>
