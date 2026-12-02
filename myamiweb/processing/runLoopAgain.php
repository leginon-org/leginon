<?php
/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 *
 *	Simple viewer to view a image using mrcmodule
 */

require_once "inc/particledata.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/processing.inc";
require_once "inc/summarytables.inc";

// IF VALUES SUBMITTED, EVALUATE DATA
if (($_POST['count'] ?? null)) {
	runLoopAgain();
} elseif (($_GET['progrunid'] ?? null)) {
	createLoopAgainForm();
} else {
	selectLoopAgainForm();
}

function programTableRow($progrunid, $sessionname, $formAction) {
	$particle = new particledata();
	$currentuser = ($_SESSION['username'] ?? null);

	$html = "";
	$html .= "<tr>\n";
	$progrunparams = $particle->getProgramRunParams($progrunid);
	// skip run if its the same session
	$html .= "  <td>".$progrunid."</td>\n";
	$html .= "  <td>".$progrunparams['progname'].".py</td>\n";
	$html .= "  <td>".$progrunparams['runname']."</td>\n";
	if ($sessionname != $progrunparams['sessionname'])
		$html .= "  <td><font color='#339933'>".$progrunparams['sessionname']."</font></td>\n";
	else
		$html .= "  <td><font color='#993333'>".$progrunparams['sessionname']."</font></td>\n";
	if ($currentuser == $progrunparams['username'])
		$html .= "  <td><font color='#339933'>".$progrunparams['username']."</font></td>\n";
	else
		$html .= "  <td><font color='#993333'>".$progrunparams['username']."</font></td>\n";
	if (($_GET['progrunid'] ?? null)) {
		$html .= "  <td></td>\n";
	} elseif ($sessionname != $progrunparams['sessionname'])	{
		$html .= "  <td><a class='btp1' href='".$formAction."&progrunid=$progrunid'>"
			."Rerun this program on this session</a></span></td>\n";
	} else {
		$html .= "  <td><a class='btp1' href='".$formAction."&progrunid=$progrunid'>"
			."already done. Rerun anyway</a></span></td>\n";
		
	}
	$html .= "</tr>\n";
	return $html;
}

function selectLoopAgainForm($extra=false, $title='Loop Again Launcher', $heading='Loop Again Launcher') {
	$expId = ($_GET['expId'] ?? null);
	$projectId = getProjectId();
	//echo "Project ID: ".$projectId." <br/>\n";
	$formAction = $_SERVER['PHP_SELF']."?expId=$expId";
	if (($_GET['showHidden'] ?? null)) $formAction.="&showHidden=True";

	$javascript.= editTextJava();

	processing_header($title, $heading, $javascript, False);
	// write out errors, if any came up:
	if ($extra)
		echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	echo "<FORM NAME='selectLoopAgainForm' method='POST' ACTION='$formAction'>\n";

	// --- Get Session Name --- //
	$sessiondata = getSessionList($projectId,$expId);
	$sessioninfo = $sessiondata['info'];
	$sessionname = $sessioninfo['Name'];

	// --- Get Loop Data --- //
	$particle = new particledata();
	$loopruns = $particle->getLoopProgramRuns();
	//echo "LOOP RUNS: '";
	//print_r($loopruns);
	//echo ($loopruns);
	//echo "'";
	if (!$loopruns || count($loopruns) == 0) {
		echo "<b>Project does not appion loop runs.</b>\n";
		exit(1);
	}

	echo "<h2>Select an Appion Loop run</h2>\n";
	echo "<table class='tableborder' border='1' cellspacing='1' cellpadding='5'>\n";
	$display_keys = array ( 'id', 'program', 'runname', 'session', 'user', '',);
	echo "<tr>\n";
	foreach($display_keys as $key) {
		echo "  <td><span class='datafield0'>".$key."</span></td>\n";
	}
	echo "</tr>\n";

	$currentuser = ($_SESSION['username'] ?? null);
	foreach ($loopruns as $looprun) {
		$progrunid = $looprun['id'];
		echo programTableRow($progrunid, $sessionname, $formAction);
	}
	echo "</table>\n";

	echo appionRef();

	processing_footer();
	exit(1);
}

function createLoopAgainForm($extra=false, $title='Loop Again Launcher', $heading='Loop Again Launcher') {
	$expId = ($_GET['expId'] ?? null);
	$projectId = getProjectId();
	$progrunid = ($_GET['progrunid'] ?? null);
	$formAction=$_SERVER['PHP_SELF']."?expId=$expId&progrunid=$progrunid";

	$javascript.= editTextJava();

	processing_header($title, $heading, $javascript, False);
	// write out errors, if any came up:
	if ($extra)
		echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	echo "<FORM NAME='createLoopAgainForm' method='POST' ACTION='$formAction'>\n";

	// --- Get Session Name --- //
	$sessiondata = getSessionList($projectId,$expId);
	$sessioninfo = $sessiondata['info'];
	$sessionname = $sessioninfo['Name'];

	// --- Get Stack Data --- //
	$particle = new particledata();

	echo "<h2>Edit and submit an Appion Loop run</h2>\n";


	echo "<h3>Old processing info</h3>\n";
	echo "<table class='tableborder' border='1' cellspacing='1' cellpadding='5'>\n";
		echo programTableRow($progrunid, $sessionname, $formAction);
	echo "</table>\n";
	echo "<br/>\n";

	// ----- Create list of parameters ------ //

	echo "<h3>Processing parameter info</h3>\n";
	$params = $particle->getProgramCommands($progrunid);
	echo "<table class='tableborder' border='1' cellspacing='1' cellpadding='5'>\n";

	$notdone = array();

	// CHECK if parallel which allows same session same name runLoopAgain
	$parallel = false;
	$samesession = false;
	$samerun = false;
	$continue = false;
	foreach ($params as $param) {
		if ($param['name'] == 'parallel') $parallel = true;
		if ($param['name'] == 'sessionname') {
			//check if same session
			if ( $sessionname == $param['value'] ) $samesession = true;
		}
		if ($param['runname'] == 'runname') {
					//check if same session
					if ( $runname == $param['value'] ) $samerun = true;
		}
		if ($param['continue'] == 'on') $continue = true;
	}
	

	echo "<tr><td colspan='3'><h4>Special parameters</h4></td></tr>\n";
	foreach ($params as $param) {
		if ($param['name'] == 'sessionname') {
			echo "<tr>\n";
			echo "  <td>".$param['name']."</td>\n";
			echo "  <td colspan='2'>$sessionname\n";
			echo "    <input type='hidden' name='sessionname' value='$sessionname' />\n";
			echo "  </td>\n";
			echo "</tr>\n";

		} elseif ($param['name'] == 'runname') {
			echo "<tr>\n";
			echo "  <td>".$param['name']."</td>\n";
			if  (!$parallel) {
				if ( substr($param['value'], -4) != "copy" )
					$runname = $param['value']."copy";
				else
					$runname = $param['value'];
			} else {
					$runname = $param['value'];
		}
			echo "  <td colspan='2'>\n";
			echo "    <input type='text' name='runname' value='"
				.$runname."' size=".(strlen($runname))." />\n";
			echo "  </td>\n";
			echo "</tr>\n";
		} elseif ($param['name'] == 'rundir') {
			echo "<tr>\n";
			echo "  <td>outdir</td>\n";
			$newrundir = preg_replace('%'.$param['sessionname'].'%', $sessionname, $param['value']);
			$newoutdir = dirname($newrundir);
			echo "  <td colspan='2'>\n";
			echo "    <input type='text' name='outdir' value='"
				.$newoutdir."' size=".(strlen($newoutdir))." />\n";
			echo "  </td>\n";
			echo "</tr>\n";
		} elseif ($param['name'] == 'projectid') {
			"";
		} elseif (strtolower($param['name']) == 'expid') {
			//not to include expid because it will be generated by showOrSubmitCommand
			continue;
		} else {
			// skip for later
			$notdone[] = $param;
		}
	}
	echo "<tr><td colspan='3'><h4>Normal parameters</h4></td></tr>\n";
	$count = 0;
	foreach ($notdone as $param) {
		$count++;
		echo "<tr>\n";
		echo "  <td>".$param['name']."</td>\n";
		echo "  <td>".$param['value']."</td>\n";
		echo "  <td>\n";
		//echo "<input type='text' name='outdir' value='$sessionpathval' size='38'>\n";
		echo "    <input type='text' name='param$count' value='"
			.$param['usage']."' size=".(strlen($param['usage']))." />\n";
		echo "  </td>\n";
		echo "</tr>\n";
	}
	echo "</table>\n";

	echo "<input type='hidden' name='count' value='$count' />\n";

	echo "<br/><br/>\n";
	if ( $parallel || !$samesession || !$samerun) {
		echo getSubmitForm("Run Loop Program Again");
	} else {
		if ( $continue != 'on' ) {
			echo "<h2><font color='#993333'>Non-Parallel Loop within the same session should not be rerun under the same name</font></h2>";
			echo "<h2><font color='#993333'>Unless it failed to commit anything<font></h2>";
		}
		echo getSubmitForm("Run Loop Program Again");
	}
	echo "<br/><br/>\n";
	
	echo appionRef();

	processing_footer();
	exit;
}

function runLoopAgain() {
	/* *******************
	PART 1: Get variables
	******************** */
	$expId = ($_GET['expId'] ?? null);
	$projectId = getProjectId();
	$runname=($_POST['runname'] ?? null);
	$outdir=($_POST['outdir'] ?? null);
	$progrunid = ($_GET['progrunid'] ?? null);
	$count = ($_POST['count'] ?? null);

	// --- Get Session Name --- //
	$sessiondata = getSessionList($projectId,$expId);
	$sessioninfo = $sessiondata['info'];
	$sessionname = $sessioninfo['Name'];

	/* *******************
	PART 2: Check for conflicts, if there is an error display the form again
	******************** */
	if (!$runname) 
		createLoopAgainForm("<B>ERROR:</B> No runname selected");

	if (!$outdir) 
		createLoopAgainForm("<B>ERROR:</B> No outdir selected");

	// make sure outdir ends with '/' and append run name
	if (substr($outdir,-1,1)!='/') $outdir.='/';
	$rundir = $outdir.$runname;

	/* *******************
	PART 3: Create program command
	******************** */
	// --- Get Program Data --- //
	$particle = new particledata();
	$progrunparams = $particle->getProgramRunParams($progrunid);
	$command = $progrunparams['progname'].".py ";

	$command.="--projectid=".getProjectId()." ";
	$command.="--rundir=$rundir ";
	$command.="--runname=$runname ";
	$command.="--session=$sessionname ";

	for($i = 1; $i<=$count; $i++) {
		$origarg = ($_POST['param'.$i] ?? null);
		$arg = trim($origarg);
		$arg = preg_replace("%;.*$%", "", $arg);
		$arg = preg_replace("%^[^-]*-%", "-", $arg);
		if ($arg)
			$command .= "$arg ";
		//echo "param$i: '$origarg' -> '$arg'<br/>\n";
	}

	/* *******************
	PART 4: Create header info, i.e., references
	******************** */
	$headinfo .= appionRef();
	
	/* *******************
	PART 5: Show or Run Command
	******************** */
	// submit command
	$progname = strtolower($progrunparams['progname']);
	$errors = showOrSubmitCommand($command, $headinfo, $progname, $nproc);

	// if error display them
	if ($errors)
		createLoopAgainForm("<b>ERROR:</b> $errors");

}



?>
