<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require '../../config.php';
require '../../inc/gradient.php';

if (!$colormap=$_GET['colormap'] ?? null)
	$colormap=false;
if (!$imgwidth=$_GET['w'] ?? null)
	$imgwidth=255;
if (!$imgheight=$_GET['h'] ?? null)
	$imgheight=1;
if (!$displaymark=$_GET['dm'] ?? null)
	$displaymark=0;
$gradientsize = ($colormap) ? 1275 : 256; 
$step = $gradientsize/$imgwidth; 
$cLeft=0;
$cTop=0;
if (!$min=$_GET['min'] ?? null)
	$min = 0;
$max = (is_numeric($_GET['max'] ?? null)) ? $_GET['max'] : $gradientsize-1;

if (!$gmin=$_GET['gmin'] ?? null)
	$gmin = 0;
$gmax = (is_numeric($_GET['gmax'] ?? null)) ? $_GET['gmax'] : $gradientsize-1;


$save=false;
 
$pic=ImageCreateTrueColor($imgwidth,$imgheight);
$gradfunc = ($colormap) ? 'getColorMap' : 'getGrayColor';
if (!empty($_GET['map'])) {
	if ($gradients=getGradient($_GET['map'])) {
		$gradfunc = 'getGradientColor';
	}
}
$black = imagecolorallocate($pic, 0, 0, 0);
$green = imagecolorallocate($pic, 0, 255, 0);
$red = imagecolorallocate($pic, 255, 0, 0);

$ratio = ($max-$min<>0) ? $gradientsize/($max-$min):0;

for($gradientval=0;$gradientval<$gradientsize;$gradientval+=$step) {
	$col = ($gradientval-$min)*$ratio;
	$col = ($col>$gmax) ? $gmax : $col;
	$col = ($col<$gmin) ? $gmin : $col;
	$col = $gradfunc($col);
	ImageFilledRectangle($pic, (int)$cLeft, 0, (int)($cLeft+$step), (int)($cTop+$imgheight), $col);
	$cLeft+=1;
}

if ($displaymark) {
	$col = $imgwidth-1;
	imageline ($pic , (int)$col , 0, (int)$col, (int)($cTop+$imgheight), $black);
	$col = $max/$step;
	imageline ($pic , (int)$col, 0, (int)$col, (int)($cTop+$imgheight), $red);
	$col = $min/$step;
	imageline ($pic , (int)$col, 0, (int)$col, (int)($cTop+$imgheight), $green);
}

function getGradientColor($col) {
	global $gradients;
	$c=$gradients[(int)$col] ?? null;
	return $c;
}

function getGrayColor($v) {
	$v = (int)$v;
	$col = ($v << 16) + ($v << 8) + $v;
	return $col;
}

function getColorMap($v) {
	$colormap = null;
	$c = floor((int)$v%255);
	if ($v<255) {
		$colormap = ((255 << 16) + ($c << 8) + 0);
	} else if ($v<255*2) {
		$colormap = (((255-$c) << 16) + (255 << 8) + 0);
	} else if ($v<255*3) {
		$colormap = ((0 << 16) + (255 << 8) + $c);
	} else if ($v<255*4) {
		$colormap = ((0 << 16) + ((255-$c) << 8) + 255);
	} else if ($v<=255*5) {
		$colormap = (($c << 16) + (0 << 8) + 255);
	} 
	return $colormap;
}

header("Content-type: image/png");
imagepng($pic);
?>
