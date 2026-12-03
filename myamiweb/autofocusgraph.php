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
$histogram = (($_GET['hg'] ?? null)==1) ? true : false;
$viewdata = ($_GET['vd'] ?? null);
$viewsql = ($_GET['vs'] ?? null);


//query order reversed so that sql dump shows the all autofocus results

$data3 = $leginondata->getFocusResultData($sessionId, 'both','all','bad');
$data2 = $leginondata->getFocusResultData($sessionId, 'Stage Z','all','ok');
$data1 = $leginondata->getFocusResultData($sessionId, 'both','all','ok');

if(empty($data3) && empty($data2) && empty($data1))
	exit();

if ($viewsql) {
	$sql = $leginondata->mysql->getSQLQuery();
	echo $sql;
	exit;
}


if ($viewdata) {
	$keys = array("timestamp", "filename", "imageId", "targetId", "defocus",
		"stigx", "stigy", "min", "drift","status","method");
	echo dumpData($data1, $keys);
	exit;
}

function TimeCallback($aVal) {
    return Date('H:i',$aVal);
}
$scale = 1e6;
$data1x = array();
$data1y = array();
if ($data1)
foreach ($data1 as $foc) {
	if (is_numeric($foc['defocus'])) {
		$data1x[] = $foc['unix_timestamp'];
		$data1y[] = $foc['defocus']*$scale;
	}
}

$data2x = array();
$data2y = array();
if ($data2)
foreach ($data2 as $foc) {
	if (is_numeric($foc['defocus'])) {
		$data2x[] = $foc['unix_timestamp'];
		$data2y[] = $foc['defocus']*$scale;
	}
}

$data3x = array();
$data3y = array();
if ($data3)
foreach ($data3 as $foc) {
	if (is_numeric($foc['defocus'])) {
		$data3x[] = $foc['unix_timestamp']-0.01;
		$data3y[] = 0.0;
		$data3x[] = $foc['unix_timestamp'];
		$data3y[] = max($data1y);
		$data3x[] = $foc['unix_timestamp']+0.01;
		$data3y[] = 0.0;
	}
} else {
		$data3x[] = $data1x[0];
		$data3y[] = 0.0;
}

$width = ($_GET['w'] ?? null);
$height = ($_GET['h'] ?? null);

if (!$data1x && !$data1y) {
	$width = 12;
	$height = 12;
	$source = blankimage($width,$height);
} else {

	$graph = new Graph(600,400,"auto");    
	$graph->SetMargin(50,40,30,70);    
	if ($histogram) {
		$histogram = new histogram($datay);
		$histogram->setBarsNumber(50);
		$rdata = $histogram->getData();
		$rdatax = $rdata['x'];
		$rdatay = $rdata['y'];

		$graph->SetScale("linlin");
		$bplot = new BarPlot($rdatay, $rdatax);
		$graph->Add($bplot);
		$graph->title->Set("Measured Defocus");
		$graph->xaxis->title->Set("defocus (micrometer)");
		$graph->yaxis->title->Set("Frequency");

	} else {

		$graph->title->Set('Date: '.Date('Y-m-d',$data1x[0]));
		$graph->SetAlphaBlending();
		$graph->SetScale("linlin"); 
		$graph->xaxis->SetLabelFormatCallback('TimeCallback');
		$graph->xaxis->SetLabelAngle(90);
		$graph->xaxis->SetTitlemargin(30);
		$graph->xaxis->SetPos("min");
		$graph->xaxis->title->Set("time");
		$graph->yaxis->title->Set("defocus (um)");

		$sp1 = new ScatterPlot($data1y,$data1x);
		$sp1->mark->SetType(MARK_CIRCLE);
		$sp1->mark->SetColor('red');
		$sp1->mark->SetWidth(4);
		$sp1->SetLegend('corrected by defocus');
		$graph->Add($sp1);

		$sp2 = new ScatterPlot($data2y,$data2x);
		$sp2->mark->SetType(MARK_FILLEDCIRCLE);
		$sp2->mark->SetColor('blue');
		$sp2->mark->SetWidth(4);
		$sp2->SetLegend('corrected by stage Z');
		$graph->Add($sp2);

		$p1 = new LinePlot($data1y,$data1x);
		$p1->SetColor("blue");
		$graph->Add($p1);

		$p2 = new LinePlot($data3y,$data3x);
		$p2->SetColor("red");
		$p2->SetLegend('failed autofocus');
		$graph->Add($p2);

// Legend
		$graph->legend->SetLayout(LEGEND_HOR);
		$graph->legend->SetColumns(3);
		$graph->legend->Pos(0.5,0.95,'center','center');
	}
	$source = $graph->Stroke(_IMG_HANDLER);
}

resample($source, $width, $height);

?>
