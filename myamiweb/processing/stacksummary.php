<?php
/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 *
 *	Simple viewer to view a image using mrcmodule
 */
$expId = ($_GET['expId'] ?? null);

require_once "inc/particledata.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/processing.inc";
require_once "inc/summarytables.inc";
  
$projectId = getProjectId();
//echo "Project ID: ".$projectId." <br/>\n";
$formAction=$_SERVER['PHP_SELF']."?expId=$expId";
if (($_GET['showHidden'] ?? null)) $formAction.="&showHidden=True";
if (($_GET['syntheticOnly'] ?? null)) $formAction.="&syntheticOnly=True";

$javascript.= editTextJava();

processing_header("Stack Report","Stack Summary Page", $javascript, False);

// --- Get Stack Data --- //
$particle = new particledata();

if (($_GET['syntheticOnly'] ?? null)) {
	if (!($_GET['showHidden'] ?? null)) {
		$stackdatas = $particle->getStackIds($expId, False, True);
		$hidestackdatas = $particle->getStackIds($expId, True, True);
	}
	else {
		$stackdatas = $particle->getStackIds($expId, True, True);
		$hidestackdatas = $stackdatas;
	}
}
else {
	if (!($_GET['showHidden'] ?? null)) {
		$stackdatas = $particle->getStackIds($expId, False, False);
		$hidestackdatas = $particle->getStackIds($expId, True, False);
	}
	else {
		$stackdatas = $particle->getStackIds($expId, True, False);
		$hidestackdatas = $stackdatas;
	}
}
	
if (count($stackdatas) != count($hidestackdatas) && !($_GET['showHidden'] ?? null)) {
	$numhidden = count($hidestackdatas) - count($stackdatas);
	echo "<a href='".$formAction."&showHidden=True'>[Show ".$numhidden." hidden stacks]</a><br/><br/>\n";
}

if ($stackdatas) {
	echo "<form name='stackform' method='post' action='$formAction'>\n";
	foreach ($stackdatas as $stackdata) {
		$stackid = $stackdata['stackid'];
		echo stacksummarytable($stackid);
	}
	echo "</form>";
} else {
	echo "<B>Session does not contain any stacks.</B>\n";
}

if (count($stackdatas) != count($hidestackdatas) && !($_GET['showHidden'] ?? null)) {
	$numhidden = count($hidestackdatas) - count($stackdatas);
	echo "<br/><a href='".$formAction."&showHidden=True'>[Show ".$numhidden." hidden stacks]</a><br/>\n";
}

processing_footer();
exit;

?>
