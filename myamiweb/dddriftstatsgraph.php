<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */
include_once "inc/project.inc";
include_once "inc/leginon.inc";
require_once "inc/graph.inc";
require_once ("processing/inc/particledata.inc");


$defaultId=1445;
$defaultpreset='hl';
$histogram=(($_GET['hg'] ?? null)==1) ? true : false;
// named as expId ensures processing database is set.
$sessionId=($_GET['expId'] ?? null) ?: $defaultId;
$preset=($_GET['preset'] ?? null) ?: $defaultpreset;
$viewdata=(($_GET['vdata'] ?? null)==1) ? true : false;
$viewsql=($_GET['vs'] ?? null);
$width=($_GET['w'] ?? null);
$height=($_GET['h'] ?? null);
#$topn=(($_GET['top'] ?? null) > 1 ) ? (int) ($_GET['top'] ?? null) : 1;
$topn=($_GET['top'] ?? null) ? (int) ($_GET['top'] ?? null) : 5;
$offsetn=($_GET['offset'] ?? null) ? (int) ($_GET['offset'] ?? null) : 0;

$data_name= ( $topn == 1 ) ? 'maximal movement':'first '.$topn.' movement average';

//function in project.inc that sets $_SESSION
//setDatabase($sessionId);

$imagestatsdata = $leginondata->getImageStats($sessionId, $preset);

$particle=new particledata;

$data = array();
$counter=0;
foreach ($imagestatsdata as $imagestats ) {
	$imageId = $imagestats['imageId'];
	$filename = $imagestats['filename'];
	$aligned_imgId = $particle->getRecentAlignedImage($imageId);
	if ($counter < 1 ) {
		$imageinfo = $leginondata->getImageInfo($aligned_imgId);
		$presets = $leginondata->getPresets($aligned_imgId, array('pixelsize'));
		// pixelsize from getPresets is camera pixel ?
		$pixelsize = ($presets['pixelsize'] ?? null)*($imageinfo['binning'] ?? null);
	}
	$shift_data = $particle->getAlignLogShiftFromDDAlignedImageId($aligned_imgId,$pixelsize*1e10);
	if (is_array($shift_data) && count($shift_data['positions']) > 1 ) {
		$shift_distances = $particle->getShiftDistancesFromPositions($shift_data['positions'],$topn+$offsetn);
		if ($topn < 2) {
		// sorted from high to low
			rsort($shift_distances);
		}
		if ( count($shift_distances) < $topn+$offsetn ) continue;
		$top_avg = array_sum(array_slice($shift_distances,$offsetn,$topn)) / $topn;
		$data[] = array('filename'=>$imagestats['filename'],'timestamp'=>$imagestats['timestamp'],'unix_timestamp'=>$imagestats['unix_timestamp'],$data_name=>$top_avg);
	}
	$counter += 1;
}
if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}

$dbemgraph= new dbemgraph($data, 'unix_timestamp', $data_name);
$dbemgraph->lineplot=false;
$dbemgraph->baselineplot=true;
$dbemgraph->baselinevalue=1;
$dbemgraph->title="$data_name between frames for preset $preset";
$dbemgraph->yaxistitle="distance (Angstrom / frame)";
$dbemgraph->setScaleType("lin","log");
if ($viewdata) {
	$dbemgraph->dumpData(array('filename', 'timestamp', $data_name));
}
if ($histogram) {
	$dbemgraph->histogram=true;
}
$dbemgraph->dim($width,$height);
$dbemgraph->graph();
?>
