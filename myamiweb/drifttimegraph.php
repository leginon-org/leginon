<?php

require_once "inc/jpgraph.php";
require_once "inc/jpgraph_line.php";
require_once "inc/jpgraph_scatter.php";
require_once "inc/jpgraph_bar.php";
require_once "inc/histogram.inc";
require_once "inc/leginon.inc";
require_once "inc/image.inc";

$defaultId= 1445;
$sessionId= (($_GET['Id'] ?? null)) ? ($_GET['Id'] ?? null) : $defaultId;
$width = ($_GET['w'] ?? null);
$height = ($_GET['h'] ?? null);
$viewdata = ($_GET['vd'] ?? null);
$viewsql = ($_GET['vs'] ?? null);

$ids = array();
$data = $leginondata->getDriftedImages($sessionId);
foreach ($data as $d) {
	$ids[]=$d['imageId'];
}
$datay=array();
$dt=array();
$total=0;
if ($ids && $dt = $leginondata->getDriftTime($ids)) {
	foreach ($dt as $d) {
		$datay[] = $d['total'];
		$total += $d['total'];
	}
	if ($total)
		$total .= " (s)";
}
if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}
if ($viewdata) {
	echo dumpData($dt);
	exit;
}
if (!$datay) {
	$width = 12;
	$height = 12;
	$source = blankimage($width,$height);
} else {
	$histogram = new histogram($datay);
	$histogram->setBarsNumber(15);
	$rdata = $histogram->getData();
	$rdatax = $rdata['x'];
	$rdatay = $rdata['y'];


	$graph = new Graph(600,400,"auto");    
	$graph->SetScale("linlin");

	$graph->img->SetMargin(40,30,20,40);

	$bplot = new BarPlot($rdatay, $rdatax);
	$graph->Add($bplot);

	$graph->title->Set("Total Drift settling time: $total");
	$graph->xaxis->title->Set("drift time(s)");
	$graph->yaxis->title->Set("Frequency");
	$source = $graph->Stroke(_IMG_HANDLER);
}
resample($source, $width, $height);
?>

