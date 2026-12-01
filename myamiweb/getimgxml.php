<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */


require_once 'inc/xmldata.inc';
require_once 'inc/image.inc';

$g=true;
if (!$sessionId=stripslashes($_GET['session'] ?? '')) {
	$g=false;
}
if (!$id=stripslashes($_GET['id'] ?? '')) {
	$g=false;
}

$preset = stripslashes($_GET['preset'] ?? '');
$t = $_GET['t'] ?? null;
$quality = null;
$filename = '';
if ($t=='png') {
        $type = "image/png";
	$ext = "png";
} else {
        $type = "image/jpeg";
	$quality=$t;
	$ext = "jpg";
}

if (!$displayparticle = $_GET['psel'] ?? null) 
	$displayparticle = false;

$gradient= ($_GET['gr'] ?? null) ?: false;
$autoscale = ($_GET['autoscale'] ?? null) ?: false;
$minpix = ($_GET['np'] ?? null) ?: 0;
$maxpix = ($_GET['xp'] ?? null) ?: 255;
$size = $_GET['s'] ?? null;
$displaytarget = (($_GET['tg'] ?? null)==1) ? true : false;
$displayscalebar = (($_GET['sb'] ?? null)==1) ? true : false;
$fft = (($_GET['fft'] ?? null)==1) ? true : false;
if (!$filter=$_GET['flt'] ?? null) 
	$filter = 'default';
if (!$binning=$_GET['binning'] ?? null) 
	$binning = 'auto';

$displayloadingtime = false;

if ($g) {
	$params = array (
		'size'=> $size,
		'minpix' => $minpix,
		'maxpix' => $maxpix,
		'filter' => $filter,
		'fft' => $fft,
		'binning' => $binning,
		'scalebar' => $displayscalebar,
		'displaytargets' => $displaytarget,
		'loadtime' => $displayloadingtime,
		'autoscale' => $autoscale,
		'ptcl' => urldecode($displayparticle)
	);

	$img = getImageXML($XML_DATA, $id, $preset, $params);

	$imagerequest = new imageRequester();
	$imagerequest->displayImageObj($img,$ext,$quality,$filename);

} else {
	Header("Content-type: image/png");
	$blkimg = blankimage();
}

?>
