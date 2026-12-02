<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require_once "inc/leginon.inc";
require_once "inc/graph.inc";

$defaultId=3956;
$defaultpreset='en';
$histogram=(($_GET['hg'] ?? null)==1) ? true : false;
$histaxis=($_GET['haxis'] ?? null) ?: 'y';
$sessionId=($_GET['Id'] ?? null) ?: $defaultId;
$preset=($_GET['preset'] ?? null) ?: $defaultpreset;
$viewdata=(($_GET['vdata'] ?? null)==1) ? true : false;
$viewsql=($_GET['vs'] ?? null);
$width=($_GET['w'] ?? null);
$height=($_GET['h'] ?? null);

$fieldname = 'phase plate plane shift';
$displayname = str_replace(' ','_',$fieldname);
$stats=false;
$imageshiftdata=$leginondata->getImageScopeXYValues($sessionId, $preset, $fieldname, $stats);

if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}
$display_x = $displayname.'_x';
$display_y = $displayname.'_y';
$axes = array($display_x,$display_y);
if ($histogram == true && $histaxis == 'x') 
	$axes = array($display_y,$display_x);
$dbemgraph= new dbemgraph($imageshiftdata, $axes[0], $axes[1]);
$dbemgraph->lineplot=False;
$dbemgraph->title=$fieldname." for preset $preset";
$dbemgraph->xaxistitle=$axes[0]." scope unit (x 1000)";
$dbemgraph->yaxistitle=$axes[1]." scope unit (x 1000)";

if ($viewdata) {
	$dbemgraph->dumpData(array('image_id', 'timestamp', 'filename', $display_x, $display_y));
}
if ($histogram) {
	$dbemgraph->histogram=true;
}
$dbemgraph->scalex(1e-3);
$dbemgraph->scaley(1e-3);
if (!$histogram) {
	$dbemgraph->proportion(0.04, false);
	$dbemgraph->dim($width,$width);
} else {
	$dbemgraph->dim($width,$height);
}
$dbemgraph->graph();

?>
