<?php

require_once "inc/leginon.inc";

$id=($_GET['id'] ?? null);
$tg = (($_GET['tg'] ?? null)) ? '&tg=1' : '';
$sb = (($_GET['sb'] ?? null)) ? '&sb=1' : '';
$minpix = (($_GET['np'] ?? null)) ? '&np='.($_GET['np'] ?? null) : '';
$maxpix = (($_GET['xp'] ?? null)) ? '&xp='.($_GET['xp'] ?? null) : '';
$fft = (($_GET['fft'] ?? null)) ? '&fft='.($_GET['fft'] ?? null) : '';
$filter = (($_GET['flt'] ?? null)) ? '&flt='.($_GET['flt'] ?? null) : '';
$binning = (($_GET['binning'] ?? null)) ? '&binning='.($_GET['binning'] ?? null) : '';
$fftbin = (($_GET['fftbin'] ?? null)) ? '&fftbin='.($_GET['fftbin'] ?? null) : '';
$autoscale = (($_GET['autoscale'] ?? null)) ? '&autoscale='.($_GET['autoscale'] ?? null) : '';
$psel = (($_GET['psel'] ?? null)) ? '&psel='.urlencode(($_GET['psel'] ?? null)) : ''; 

$options = $tg.$sb.$minpix.$maxpix.$fft.$filter.$fftbin.$binning.$autoscale.$psel;

$filename = $leginondata->getFilenameFromId($id);
$imgsrc = "getimg.php?preset=".($_GET['preset'] ?? null)."&session=".($_GET['session'] ?? null)."&id=".$id."&t=png&s=0".$options;
?>
<html>
<head>
<title>
<?php echo $filename; ?>
</title>
<script>
function init() {
	this.focus();
}
</script>
</head>
<body leftmargin="0" topmargin="0" bottommargin="0" marginwidth="0" marginheight="0" onload="init();">
<img name="newimgmv" id="imgmvId" border="0" src="<?php echo $imgsrc; ?>" >
</body>
</html>
