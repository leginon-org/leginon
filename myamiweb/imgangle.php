<?php

require_once "inc/graphutil.inc";

$angle=($_GET['a'] ?? null);
$w=16;
$h=16;
$cx=$w/2;
$cy=$h/2;
$cw=$w*.9;
$ch=$h*.9;
$angle_rad=$angle*PI()/180;

$img = imagecreatetruecolor($w,$h);
$b=imagecolorallocate($img,255,255,255);
imagefill($img,0,0, $b);
imagecolortransparent($img,$b);
$t=imagecolorallocate($img,189,206,221);
$rt=imagecolorallocate($img,255,0,0);
imageellipse($img,(int)$cx,(int)$cy,(int)($cw+2),(int)($ch+2),$t);
imageline($img,(int)($cx-$cw/2),(int)$cy,(int)($cx+$cw/2),(int)$cy,$t);
$poly = array 
			(
			$cx-$cw/2,$cy,
			$cx-$cw/2,$cy,
			$cx+$cw/2,$cy,
			$cx+$cw/2,$cy
		);

$graphutil = new graphutil();
$poly = $graphutil->rotatePoly($poly, $angle_rad, $cx, $cy);
imagepolygon($img, $poly, $rt);

header("Content-type: image/png");
imagepng($img);
?>
