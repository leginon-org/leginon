<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

include_once ("inc/particledata.inc");
include_once ("inc/jpgraph.php");
include_once ("inc/jpgraph_utils.inc.php");
include_once ("inc/jpgraph_line.php");
require_once "inc/jpgraph_plotline.php";
include_once ("inc/jpgraph_scatter.php");
require_once ("inc/leginon.inc");
require_once "inc/project.inc";

define (PARTICLE_DB, ($_SESSION['processingdb'] ?? null));

$fsc=($_GET['fscfile'] ?? null);
$width=($_GET['width'] ?? null);
$height=($_GET['height'] ?? null);
$nomargin=($_GET['nomargin'] ?? null);
$apix=($_GET['apix'] ?? null);
$box=($_GET['box'] ?? null);
$fscid=($_GET['fscid'] ?? null);
$half=($_GET['half'] ?? null);

if (!$width || !$height){
	$width=800;
	$height=600;
}

if (!$apix) $apix=1;
if (!$box) $box=100;

$sx = array();
$sy = array();

if ($fscid) {
	$particle=new particledata;
	$data = $particle->getFscFromRefinementDataId($fscid);
	//var_dump($data);
	foreach ($data as $line) {
		$sx[]=$line['pix'];
		$sy[]=$line['value'];
		$xpix[]=sprintf("%.2f",$box*$apix/$line['pix']);
	}
}

else {
	$data = file($fsc);
	if (is_array($data))
		foreach ($data as $line) {
			$line=rtrim($line);
			list($x,$sy[])=preg_split("%\t%",$line);
			$sx[]=$x;
			// convert pixels to resolution in angstroms
			$res = $box*$apix/$x;
			$xpix[] = sprintf("%.2f",$res);
			// hack to not show everything
			if ($half && $res < $half/3.0)
				break;
		}
}

// Setup the basic graph
$graph = new Graph($width,$height,"auto");
//$graph->SetScale("linlin");

$last=end($sx);
$graph->SetAlphaBlending();

if (!$nomargin) {
	$graph->SetScale("linlin",0.0,1.0,$sx[0],$last);
	//Margin: Left, Right, Top, Bottom
	$graph->img->SetMargin(45, 10, 15, 80);	
	$graph->title->Set('Fourier Shell Correlation ');
	$graph->xaxis->SetTitlemargin(40);
	$graph->xaxis->title->Set("Resolution (A/pix)");
	$graph->yaxis->SetTitlemargin(30);
	$graph->yaxis->title->Set("Correlation");
	$graph->xaxis->SetTickLabels($xpix);
	$graph->xaxis->SetLabelAngle(90);
	$graph->AddLine(new PlotLine(HORIZONTAL,0.5,"black",1));
} else {
	$graph->SetScale("intlin",0.0,1.0,$sx[0],$last);
	$graph->img->SetMargin(2,4,4,4);	
	$graph->ygrid->Show(false,false);
	$graph->xgrid->Show(false,false);
	$graph->xaxis->Hide(true);
	//$graph->AddLine(new PlotLine(HORIZONTAL,0,"black",1));
}  

$lp1 = new LinePlot($sy,$sx);
$lp1->SetColor('blue');
$lp1->SetWeight(1);

$graph->Add($lp1);

$graph->Stroke();

?>
