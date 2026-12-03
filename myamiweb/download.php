<?php
require_once 'inc/leginon.inc';
require_once 'inc/image.inc';
require_once "inc/imagerequest.inc";
$imgId  = ($_GET['id'] ?? null);
$preset = ($_GET['preset'] ?? null);
$fft = (($_GET['fft'] ?? null)==1) ? true : false;
$format = ($_GET['f'] ?? null) ?: false;
$sb = (($_GET['sb'] ?? null)==1) ? true : false;
$newimage = $leginondata->findImage($imgId, $preset);
$imgId = $newimage['id'] ?? null;
$imageinfo = $leginondata->getImageInfo($imgId);
$sessionId = $imageinfo['sessionId'] ?? null;
if (!$sessionId) {
	$sessionInfo = $leginondata->getSessionInfoFromImage($imgId);
	$sessionId = $sessionInfo['sessionId'] ?? null;
}
$path = $leginondata->getImagePath($sessionId);

//Block unauthorized user
checkExptAccessPrivilege($sessionId,'data');

$pic = getImageFile($leginondata,$imgId,$preset,false,$fft);

$size=filesize($pic);

if (file_exists($pic))  {
	$filename= basename($pic);
	if ($format && $format!="mrc") {
		if ($format=="tiff") {
			$fileformat="TIFF";
			$fileext="tif";
		}
		if ($format=="jpeg") {
			$fileformat="JPEG";
			$fileext="jpg";
		}
		// png had no branch, so redux was asked for format null and its error text was saved as the file
		if ($format=="png") {
			$fileformat="PNG";
			$fileext="png";
		}
		$imagerequest = new imageRequester();
		$imgstr = $imagerequest->requestDefaultFullImage($pic,$fileformat,$fft);
		$filename= preg_replace("%mrc$%",$fileext,$filename);
		$tmpfile=tempnam("/tmp", "leginon");
		if ($sb && $format=="jpeg"){
		    $img = imagecreatefromstring($imgstr);
		    $display_pixelsize = getDisplayPixelSize($img,$imageinfo,$fft,'a',array($imageinfo['dimx'] ?? null));
		    $img = addScaleBarRingToImage($img,$display_pixelsize,$fft,'a', $imageinfo['is_diffraction'] ?? false);
		    imagejpeg($img, $tmpfile);
		    $pic=$tmpfile;
		    $size=filesize($pic);
		}
		else{
		file_put_contents($tmpfile,$imgstr);
		$pic=$tmpfile;
		$size=filesize($pic);
		}
	}
	header("Content-Type: application/octet-stream");
	header("Content-Type: application/force-download");
	header("Content-Type: application/download");
	header("Content-Length: $size");
	header('Content-Disposition: attachment; filename="'.$filename.'"');	
	readfile($pic);
} else {
echo "
<script>
alert('file: $pic \\n is not available');
history.go(-1);
</script>
";
}
?>
