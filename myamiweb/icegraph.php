<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require_once "inc/leginon.inc";
require_once "inc/graph.inc";

$defaultId= 1445;
$defaultpreset='hl';
$sessionId= ($_GET['Id'] ?? null) ?: $defaultId;
$preset = ($_GET['preset'] ?? null) ?: $defaultpreset;
$viewdata = (($_GET['vdata'] ?? null)==1) ? true : false;
$viewsql = ($_GET['vs'] ?? null);

$histogram= true;
$histaxis=($_GET['haxis'] ?? null) ?: 'y';
$width=($_GET['w'] ?? null);
$height=($_GET['h'] ?? null);

$thicknessdata = $leginondata->getIceThickness($sessionId, $preset);
foreach($thicknessdata as $t) {
	$data[] = $t['thickness-mean'];
}
if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}
if ($viewdata) {
	$keys = array("timestamp", "thickness-mean");
	echo dumpData($thicknessdata, $keys);
	exit;
}

if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}
$display_x = 'timestamp';
$display_y = 'thickness-mean';
$axes = array($display_x,$display_y);
if ($histogram == true && $histaxis == 'x') 
	$axes = array($display_y,$display_x);
$dbemgraph= new dbemgraph($thicknessdata, $axes[0], $axes[1]);
$dbemgraph->lineplot=False;
$dbemgraph->title="Ice Thickness histogram for preset $preset";
$dbemgraph->yaxistitle=$axes[1];

if ($viewdata) {
	$keys = array("timestamp", "thickness-mean");
	echo dumpData($thicknessdata, $keys);
	$dbemgraph->dumpData(array($display_x, $display_y));
}
if ($histogram) {
	$dbemgraph->histogram=true;
}

$dbemgraph->scalex(1e-3);
$dbemgraph->scaley(1e-3);
$dbemgraph->dim($width,$height);
$dbemgraph->graph();

?>
?>
