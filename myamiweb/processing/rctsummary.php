<?php
/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 *
 */

require_once "inc/particledata.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/viewer.inc";
require_once "inc/processing.inc";
  
// check if coming directly from a session
$expId = ($_GET['expId'] ?? null);
if ($expId) {
	$sessionId=$expId;
	$formAction=$_SERVER['PHP_SELF']."?expId=$expId";
} else {
	$sessionId=($_POST['sessionId'] ?? null);
	$formAction=$_SERVER['PHP_SELF'];
}
if (($_GET['showHidden'] ?? null))
	$formAction.="&showHidden=1";
$projectId = getProjectId();

$javascript = "<script src='../js/viewer.js'></script>\n";
$javascript.= editTextJava();

processing_header("RCT Volume Summary","RCT Volume Summary Page", $javascript);

// edit description form
echo "<form name='rctform' method='post' action='$formAction'>\n";

// --- Get Stack Data
$particle = new particledata();

// --- Get RCT Data
$rctRuns = $particle->getRctRunsFromSession($sessionId, False);

if (!($_GET['showHidden'] ?? null)) {
	$rctRuns = $particle->getRctRunsFromSession($sessionId, False);
	$hiderctRuns = $particle->getRctRunsFromSession($sessionId, True);
} else {
	$rctRuns = $particle->getRctRunsFromSession($sessionId, True);
	$hiderctRuns = $rctRuns;
}

if (!($_GET['showHidden'] ?? null) && count($rctRuns) != count($hiderctRuns)) {
	$numhidden = count($hiderctRuns) - count($rctRuns);
	echo "<a href='".$_SERVER['PHP_SELF']."?expId=$expId&showHidden=1'>[Show ".$numhidden." hidden rct runs]</a><br/><br/>\n";
} elseif (($_GET['showHidden'] ?? null)) {
	echo "<a href='".$_SERVER['PHP_SELF']."?expId=$expId&showHidden=0'>[Hide hidden rct runs]</a><br/><br/>\n";
}

if ($rctRuns) { 

	$html = "<table class='tableborder' border='1' cellspacing='1' cellpadding='5'>\n";
	$html .= "<TR>\n";
	$display_keys = array ( 'defid', 'name', 'image', 'num part', 'pixel size', 'box size', 'fsc res', 'rmeasure', 'description');
	foreach($display_keys as $key) {
		$html .= "<td><span class='datafield0'>".$key."</span> </TD> ";
	}

	srand(time());
	foreach ($rctRuns as $rctrun) {
		$rctid = $rctrun['DEF_id'];
		$numpart = commafy($rctrun['numpart']);

		// update description
		if (($_POST['updateDesc'.$rctid] ?? null)) {
			updateDescription('ApRctRunData', $rctid, ($_POST['newdescription'.$rctid] ?? null));
			$rctrun['description']=($_POST['newdescription'.$rctrun] ?? null);
		}

		if (($_POST['hideItem'.$rctid] ?? null) == 'hide') {
			$particle->updateHide('ApRctRunData', $rctid, '1');
			$rctrun['hidden']=1;
		} elseif (($_POST['unhideItem'.$rctid] ?? null) == 'unhide') {
			$particle->updateHide('ApRctRunData', $rctid, '0');
			$rctrun['hidden']=0;
		}

		// GET INFO
		$stackcount= commafy($particle->getNumStackParticles($rctrun['REF|ApStackData|tiltstack']));
		$stackmpix = $particle->getStackPixelSizeFromStackId($rctrun['REF|ApStackData|tiltstack']);
		$stackapix = format_angstrom_number($stackmpix);

		// PRINT INFO
		$html .= "<TR>\n";
		// runid and hide
		$html .= "<TD valign='center' align='center'>$rctrun[DEF_id]\n";
		if ($rctrun['hidden'] == 1) {
			$html.= "<br/><font color='#cc0000'>HIDDEN</font>\n";
			$html.= " <input class='edit' type='submit' name='unhideItem".$rctid."' value='unhide'>\n";
		} else $html .= "<br/><input class='edit' type='submit' name='hideItem".$rctid."' value='hide'>\n";
		$html .= "</td>\n";

		// runname and link
		$html .= "<TD valign='center' align='center'>"
			."<A HREF='rctreport.php?expId=$expId&rctId=$rctrun[DEF_id]'>$rctrun[runname]</A></td>\n";



		// SAMPLE PNG FILE

		$giffiles = glob($rctrun['path']."/volume*".$rctrun['numiter'].".mrc.animate.gif");
		$pngfiles = glob($rctrun['path']."/volume*".$rctrun['numiter'].".mrc.1.png");
		if ($giffiles && file_exists($giffiles[0]))
			$html .= "<td valign='center' align='center'><img src='loadimg.php?rawgif=1&filename=".$giffiles[0]."' height='128'></td>\n";
		elseif ($pngfiles && file_exists($pngfiles[0]))
			$html .= "<td valign='center' align='center'><img src='loadimg.php?h=128&filename=".$pngfiles[0]."' height='128'></TD>\n";
		else
			$html .= "<td></TD>\n";

		// NUMBER OF PARTICLES
		if ($numpart)
			$html .= "<TD valign='center' align='center'>$numpart<br/>of<br/>$stackcount</TD>\n";
		else
			$html .= "<td></TD>\n";

		// APIX
		$html .= "<TD valign='center' align='center'>$stackapix</TD>\n";

		// BOXSIZE
		$boxsize = $rctrun['boxsize'];
		$html .= "<TD valign='center' align='center'>$boxsize </TD>\n";

		// RESOLUTION
		if ($rctrun['fsc']) {
			$html .= "<TD valign='center' align='center'>\n".round($rctrun['fsc'],2)." &Aring;<br/>\n";

			$halfint = (int) floor($rctrun['fsc']);
			$fscfile = $rctrun['path']."/".$rctrun['fscfile'];
			$html .= "<a href='fscplot.php?expId=$expId&width=800&height=600&apix=$stackapix&box=$boxsize&fscfile=$fscfile&half=$halfint'>"
			."<img border='0' src='fscplot.php?expId=$expId&width=120&height=90&apix=$stackapix&box=$boxsize"
			."&nomargin=TRUE&fscfile=$fscfile&half=$halfint'></a>\n";
			$html .= "</td>\n";

			$html .= "<TD valign='center' align='center'>\n".round($rctrun['rmeas'],2)." &Aring;</TD>\n";
		} else {
			$html .= "<td></TD>\n<td></TD>\n";
		}

		# add edit button to description if logged in
		$descDiv = (($_SESSION['username'] ?? null)) ? editButton($rctid,$rctrun['description']) : $rctrun['description'];

		$html .= "<td>$descDiv</td>\n";
		$html .= "</tr>\n";
	}

	$html .= "</table>\n";
	echo $html;
} else {
	echo "no rct volume information available";
}

if (!($_GET['showHidden'] ?? null) && count($rctRuns) != count($hiderctRuns)) {
	$numhidden = count($hiderctRuns) - count($rctRuns);
	echo "<a href='".$formAction."&showHidden=1'>[Show ".$numhidden." hidden rct runs]</a><br/><br/>\n";
} elseif (($_GET['showHidden'] ?? null)) {
	echo "<a href='".$formAction."&showHidden=0'>[Hide hidden rct runs]</a><br/><br/>\n";
}

processing_footer();
?>
