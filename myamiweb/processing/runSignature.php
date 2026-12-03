<?php
/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see http://leginon.org
 *
 *	Simple viewer to view a image using mrcmodule
 */

require_once "inc/particledata.inc";
require_once "inc/viewer.inc";
require_once "inc/processing.inc";
require_once "inc/appionloop.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";

// IF VALUES SUBMITTED, EVALUATE DATA
if ($_POST['process'] ?? null) {
	runSignaturePicker();
}

// CREATE FORM PAGE
elseif ($_POST['templates'] ?? null) { 
	createSigForm();
}

// MAKE THE TEMPLATE SELECTION FORM
else {
	createTemplateForm();
}

/*
**
**
** TEMPLATE SELECT FORM
**
**
*/

function createTemplateForm($extra=False) {
	// only set when the session has templates (block below)
	$javafunctions = '';
	$templatetable = '';
	// check if coming directly from a session
	$expId = ($_GET['expId'] ?? null);
	$formAction=$_SERVER['PHP_SELF'];	
	$projectId=getProjectId();

	// retrieve template info from database for this project
	if ($expId){
		$formAction=$_SERVER['PHP_SELF']."?expId=$expId";
	}

	// if user wants to use templates from another project

	if (is_numeric($projectId)) {
		$particle=new particleData;
		$templateData=$particle->getTemplatesFromProject($projectId);
	}

	// extract template info
	if ($templateData) {
		$templatenum=1;
		$javafunctions="<script type='text/javascript'>\n";
		$templatetable="<table class='tableborder' border='1' cellpadding='5'>\n";
		$numtemplates = count($templateData);
		foreach($templateData as $templateinfo) {
			if ($templatenum%2 == 1)
				$templatetable.="<tr><td align='left'>\n";
			else
				$templatetable.="<td align='left'>\n";
			if (is_array($templateinfo)) {
				$filename = $templateinfo['path'] ."/".$templateinfo['templatename'];
				$checkboxname='template'.$templatenum;
				$templaterundata = $particle->getRecentTemplateRunFromId($templateinfo['DEF_id']);
				// create the javascript functions to enable/disable the templates
				$javafunctions.="function enable".$checkboxname."() {
					if (document.viewerform.$checkboxname.checked){
						 document.viewerform.".$checkboxname."strt.disabled=false;
						 document.viewerform.".$checkboxname."end.disabled=false;
						 document.viewerform.".$checkboxname."incr.disabled=false;
					 }
					 else {
						 document.viewerform.".$checkboxname."strt.disabled=true;
						 document.viewerform.".$checkboxname."end.disabled=true;
						 document.viewerform.".$checkboxname."incr.disabled=true;
					 }
				}\n";
				// create the image template table
				$templatetable.="<img src='loadimg.php?filename=$filename&w=120' width='120'>\n";
				$templatetable.="<br/>\n";
				$templatetable.="Template ID: <i>&nbsp;$templateinfo[DEF_id]</i><br/>\n";
				$templatetable.="Diameter:    <i>&nbsp;$templateinfo[diam] &Aring;</i><br/>\n";
				$templatetable.="Pixel Size:  <i>&nbsp;$templateinfo[apix] &Aring;</i><br/>\n";


				// Table separator
				$templatetable.="</td><td align='left' border=1>\n";

				// set parameters
				$templatetable.="<input type='hidden' name='templateId".$templatenum."' value='$templateinfo[DEF_id]'>\n";
				$templatetable.="<input type='checkbox' name='$checkboxname' onclick='enable".$checkboxname."()'>\n";
				$templatetable.="<b>Use Template $templateinfo[DEF_id]</b>\n";
				$templatetable.="<br/>\n";
				$templatetable.="<table width='200'><tr><td>\n";
				$templatetable.="<b>Description:</b>&nbsp;<font size='-2'>$templateinfo[description]</font>\n";
				$templatetable.="</td></tr></table>\n";
				$templatenum++;
			}
			if ($templatenum%2 == 1)
				$templatetable.="</td></tr>\n";
			else
				$templatetable.="</td>\n";
		}
		if ($templatenum%2!=1 && $templatenum>2) $templatetable.="<td></td><td></td>\n";
		$javafunctions.="</SCRIPT>\n";
		$templatetable.="</tr></table>\n";
	}
	$javafunctions.="<script src='../js/viewer.js'></script>\n";

	processing_header("Signature Launcher","Automated Particle Selection with Signature",$javafunctions);
	if ($extra) echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	echo"<FORM name='viewerform' method='POST' ACTION='$formAction'><P>\n";
	if ($templatetable) {
		echo"
			<CENTER>
			<input type='submit' name='templates' value='Use These Templates'>
			</CENTER>\n
			$templatetable
			<CENTER>
			<input type='hidden' name='numtemplates' value='$numtemplates'>
			<input type='submit' name='templates' value='Use These Templates'>
			</CENTER>\n";
	}
	else echo "<b>Project does not contain any templates.</b>\n";
	echo"</FORM>\n";
	processing_footer();
	exit;
}

/*
**
**
** MAIN FORM
**
**
*/

function createSigForm($extra=false, $title='Signature Launcher', 
 $heading='Automated Particle Selection with Signature', $results=false) {
	// check if coming directly from a session
	$expId = ($_GET['expId'] ?? null);
	if ($expId) {
		$sessionId=$expId;
		$formAction=$_SERVER['PHP_SELF']."?expId=$expId";
	}
	else {
		$sessionId=($_POST['sessionId'] ?? null);
		$formAction=$_SERVER['PHP_SELF'];	
	}
	$projectId=getProjectId();

	$numtemplates=($_POST['numtemplates'] ?? null);
	$templateForm='';
	$templateTable="<table class='tableborder'><tr><td>\n";
	$templateCheck='';

	$particle=new particleData;
	$prtlruns = count($particle->getParticleRunIds($sessionId, True));

	$defdiam = 0;
	$numtemplatesused = 0;
	for ($i=1; $i<=$numtemplates; $i++) {
		$templateimg="template".$i;
		if (($_POST[$templateimg] ?? null)){

			$numtemplatesused++;
			$templateIdName="templateId".$i;
			$templateId=($_POST[$templateIdName] ?? null);
			$templateList.=$i.":".$templateId.",";
			$templateinfo=$particle->getTemplatesFromId($templateId);

			// set default mask diameter
			if ($defdiam == 0) {
				$tempdiam = $templateinfo['diam'];
				if ($tempdiam)
					$defdiam = $tempdiam*1.3;
			}

			$filename=$templateinfo['path']."/".$templateinfo['templatename'];
			$templateTable.="<td VALIGN='TOP'><img src='loadimg.php?filename=$filename&rescale=True' WIDTH='200'><br>\n";
			if (!$start && !$end && !$incr) $templateTable.="<b>no rotation</b>\n";
			elseif ($start=='' || !$end || !$incr) {
				echo "<b>Error in template $i</b><br> missing rotation parameter - fix this<br>\n";
				echo "starting angle: $start<br>ending angle: $end<br>increment: $incr<br>\n";
				exit;
			}	
			else {
				$templateTable.="<b>starting angle:</b> $start<br>\n";
				$templateTable.="<b>ending angle:</b> $end<br>\n";
				$templateTable.="<b>angular incr:</b> $incr</td>\n";
			}
			$templateForm.="<input type='hidden' name='$templateIdName' value='$templateId'>\n";
			$templateForm.="<input type='hidden' name='$templateimg' value='$templateId'>\n";
		}
	}



	// check that there are templates, remove last comma
	if (!$templateList) createTemplateForm("ERROR: Choose a template");
	$templateList=substr($templateList,0,-1);
	$javafunctions="
	<script src='../js/viewer.js'></script>
	<script LANGUAGE='JavaScript'>
		 function enabledtest(){
			 if (document.viewerform.testimage.checked){
				document.viewerform.testfilename.disabled=false;
				document.viewerform.testfilename.value='';
				document.viewerform.commit.disabled=true;
				document.viewerform.commit.checked=false;
			 }	
			 else {
				document.viewerform.testfilename.disabled=true;
				document.viewerform.testfilename.value='mrc file name';
				document.viewerform.commit.disabled=false;
				document.viewerform.commit.checked=true;
			 }
		 }
	</SCRIPT>\n";
	$javafunctions .= writeJavaPopupFunctions('appion');
	processing_header($title,$heading,$javafunctions,True);

	// write out errors, if any came up:
	if ($extra) {
		echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	}
	if ($results) echo "$results<hr />\n";
	echo"
	<form name='viewerform' method='POST' ACTION='$formAction'>
	<input type='HIDDEN' name='lastSessionId' value='$sessionId'>\n";
	$sessiondata=getSessionList($projectId,$sessionId);
	$sessioninfo=$sessiondata['info'];
	$lastrunnumber = $particle->getLastRunNumberForType($sessionId,'ApSelectionRunData','name'); 
	// Set any existing parameters in form
	$defrunname = ($_POST['runname'] ?? null) ?: 'signaturerun'.($lastrunnumber+1);
	$testcheck = (($_POST['testimage'] ?? null)=='on') ? 'CHECKED' : '';
	$testdisabled = (($_POST['testimage'] ?? null)=='on') ? '' : 'DISABLED';
	$testvalue = (($_POST['testimage'] ?? null)=='on') ? ($_POST['testfilename'] ?? null) : 'mrc file name';
	$diam = ($_POST['diam'] ?? null) ?: $defdiam;
	$keepallcheck = (($_POST['keepall'] ?? null)=='on') ? 'CHECKED' : '';
	$mirrorsv = (($_POST['mirrors'] ?? null)=='on') ? 'CHECKED' : '';

	echo"
	<table border=0 class=tableborder cellpadding=15>
	<tr>
		<td valign='top'>";
	srand(time());
	if ((rand()%2) < 3) {
		echo"<center><img src='img/signature.jpg' WIDTH='300'></center><br />\n";
	}

	createAppionLoopTable($sessiondata, $defrunname, "extract");

	echo "<input type='checkbox' name='keepall' $keepallcheck>\n";
	echo "Do not delete .dwn.mrc files after finishing\n";
	echo "<br />\n";

	echo "</td><td class='tablebg'>\n";
	echo "<b>Particle Diameter:</b><br>\n";
	echo "<input type='text' name='diam' value='$diam' SIZE='4'>&nbsp;\n";
	echo "Particle diameter <FONT SIZE=-2><I>(in &Aring;ngstroms)</I></FONT>\n";
	echo "<br/>\n";

	echo "<input type='checkbox' name='mirrors' $mirrorsv>\n";
	echo docpop('mirror','Use template mirrors');
	echo "<br/><br/>\n";

	$threshv = ($_POST['thresh'] ?? null) ?: 0.5;
	$lpv = (($_POST['lp'] ?? null) || ($_POST['process'] ?? null)) ? ($_POST['lp'] ?? null) : '15';
	$hpv = (($_POST['hp'] ?? null) || ($_POST['process'] ?? null)) ? ($_POST['hp'] ?? null) : '0';
	$binv = (int) ($_POST['bin'] ?? null) ?: '4';
	$medianv = (int) (($_POST['median'] ?? null) || ($_POST['process'] ?? null)) ? ($_POST['median'] ?? null) : '2';
	$pixlimitv = (($_POST['pixlimit'] ?? null) || ($_POST['process'] ?? null)) ? ($_POST['pixlimit'] ?? null) : '4.0';
	$invertv = (($_POST['invert'] ?? null)=="on") ? "CHECKED" : "";
	$defocpairv = (($_POST['defocpair'] ?? null)=="on") ? "CHECKED" : "";
	$planeregv = (($_POST['planereg'] ?? null)=="off") ? "" : "CHECKED";
	$overlapmultv = ($_POST['overlapmult'] ?? null) ?: '1.5';

	echo "<B>Peak thresholds:</B><br/>\n";
	echo "<input type='text' name='thresh' VALUE='$threshv' size='4'>\n";
	echo docpop('minthresh',' Minimum threshold');
	echo "<br />\n";
	echo "<input type='text' name='overlapmult' VALUE='$overlapmultv' size='4'>\n";
	echo docpop('overlapmult',' Minimum peak overlap distance multiple');
	echo "<br />\n";
	echo "<input type='checkbox' name='invert' $invertv>\n";
	echo docpop('invert',' Invert image density');
	echo "<br />\n";
	echo "<br />\n";

	echo"<b>Filter Values:</b><br />\n";

	echo "<input type='text' name='lp' VALUE='$lpv' size='4'>\n";
	echo docpop('lpval',' Low Pass');
	echo "<font size=-2><I>(in &Aring;ngstroms; 0 = off)</I></font><br />\n";

	echo "<input type='text' name='hp' VALUE='$hpv' size='4'>\n";
	echo docpop('hpval', 'High Pass');
	echo "<font size=-2><I>(in &Aring;ngstroms; 0 = off)</I></font><br />\n";

	echo "<input type='text' name='median' VALUE='$medianv' size='4'>\n";
	echo docpop('medianval',' Median');
	echo "<font size=-2><I>(in pixels; 0 = off)</I></font><br />\n";

	echo "<input type='text' name='pixlimit' VALUE='$pixlimitv' size='4'>\n";
	echo docpop('pixlimit',' Pixel Limit');
	echo "<font size=-2><I>(in Standard Deviations; 0 = off)</I></font><br />\n";

	echo "<input type='text' name='bin' VALUE='$binv' size='4'>\n";
	echo docpop('binval',' Binning');
	echo "<font size=-2><I>(power of 2)</I></font><br />\n";

	echo "<input type='checkbox' name='planereg' $planeregv>\n";
	echo docpop('planereg','Plane regression');
	echo "<br />\n";

	echo "<br />\n";
	echo "<B>Defocal pairs:</B><br />\n";
	echo "<input type='checkbox' name='defocpair' $defocpairv>\n";
	echo docpop('defocpair',' Calculate shifts for defocal pairs');
	echo "<br />\n";
	echo "<br />\n";


	echo "
		</td>
	</tr>
	<tr>
		<td COLSPAN='2' ALIGN='CENTER'>
		<HR>
		<input type='checkbox' name='testimage' onclick='enabledtest(this)' $testcheck>
		Test these settings on image:
		<input type='text' name='testfilename' $testdisabled value='$testvalue' SIZE='45'>
		<hr />
	";
	echo getSubmitForm("Run Signature");
	echo"
		</td>
	</tr>
	</table>
	<b>Using Templates:</b>
	<table><tr>
		<td>\n";
	// Display the templates that will be used for Signature 
	echo "<input type='hidden' name='templateList' value='$templateList'>\n";
	echo "<input type='hidden' name='templates' value='continue'>\n";
	echo "<input type='hidden' name='numtemplates' value='$numtemplates'>\n";
	echo "<input type='hidden' name='numtemplatesused' value='$numtemplatesused'>\n";
	echo "$templateForm\n";
	echo "$templateTable\n";
	echo "
		</td>
	</tr></table>
	</form>\n";

	echo referenceBox("SIGNATURE: a single-particle selection system for molecular electron microscopy.", 2007, "Chen JZ, Grigorieff N.", "J Struct Biol.", 157, 1, 16870473, false, false, "img/signature.jpg");

	processing_footer();
	exit;
}

/*
**
**
** RUN THE FUNCTION
**
**
*/

function runSignaturePicker() {
		$headinfo = '';
	/* *******************
	PART 1: Get variables
	******************** */
	$expId   = ($_GET['expId'] ?? null);
	$outdir  = ($_POST['outdir'] ?? null);
	$runname = ($_POST['runname'] ?? null);

	$keepall = (($_POST['keepall'] ?? null)=='on') ? "<font color='green'>true</font>" : "<font color='red'>false</font>";
	$mirrors = (($_POST['mirrors'] ?? null)=='on') ? "<font color='green'>true</font>" : "<font color='red'>false</font>";

	$numtemplatesused = ($_POST['numtemplatesused'] ?? null);

	if (($_POST['testimage'] ?? null)=="on") {
		if ($_POST['testfilename'] ?? null) $testimage=trim($_POST['testfilename'] ?? null);
		// replace other spaces with commas
		$testimage = preg_replace("% %",",",$testimage);
		$testimage = preg_replace("%,,%",",",$testimage);
		
		$nproc = 1;
		if ($numtemplatesused >= 2 && $numtemplatesused <= 8)
			$nproc = $numtemplatesused;
		elseif ($numtemplatesused > 8)
			$nproc = 8;
	}
	
	/* *******************
	PART 2: Check for conflicts, if there is an error display the form again
	******************** */

	/* *******************
	PART 3: Create program command
	******************** */
	
	$command ="signaturePicker.py ";

	$apcommand = parseAppionLoopParams($_POST);
	if ($apcommand[0] == "<") {
		createSigForm($apcommand);
		exit;
	}
	$command .= $apcommand;

	$partcommand = parseParticleLoopParams($_POST);
	if ($partcommand[0] == "<") {
		createSigForm($partcommand);
		exit;
	}
	$command .= $partcommand;

	// get the list of templates
	$templatenum=1;
	$templateList = ($_POST['templateList'] ?? null);
	$templates=preg_split("%,%", $templateList);
	$templateliststr = "";
	foreach ($templates as $template) {
		list($num, $templateid) = preg_split("%:%",$template);
		$templateliststr .= $templateid.",";
		$templatenum++;
	}
	// remove extra commas and x's
	$templateliststr = substr($templateliststr,0,-1);

	$command.="--template-list=$templateliststr ";

	if (($_POST['keepall'] ?? null)=='on')
		$command.="--keepall ";
	if (($_POST['mirrors'] ?? null)=='on')
		$command.="--use-mirrors ";
	
	/* *******************
	PART 4: Create header info, i.e., references
	******************** */
	$headinfo .= referenceBox("SIGNATURE: a single-particle selection system for molecular electron microscopy.", 2007, "Chen JZ, Grigorieff N.", "J Struct Biol.", 157, 1, 16870473, false, "img/signature.jpg");
	
	/* *******************
	PART 5: Show or Run Command
	******************** */

	// submit command
	$errors = showOrSubmitCommand($command, $headinfo, 'signature', $nproc, $testimage);

	// if error display them
	if ($errors) {
		createSigForm("<b>ERROR:</b> $errors");
	} else if ($testimage) {
		// add the appion wrapper to the command for display
		$wrappedcmd = addAppionWrapper($command);
		
		if (substr($outdir,-1,1)!='/') $outdir.='/';
		$results = "<table width='600' border='0'>\n";
		$results.= "<tr><td>\n";
		$results.= "<b>Signature Picker Command:</b><br />$wrappedcmd";
		$results.= "</td></tr></table>\n";
		$results.= "<br />\n";
		$testjpg=preg_replace("%.mrc%","",$testimage);

		$jpgimg=$outdir.$runname."/jpgs/".$testjpg.".prtl.jpg";
		$ccclist = glob($outdir.$runname."/maps/".$testjpg."*.jpg");
		$results.= writeTestResults($jpgimg,$ccclist,$bin=($_POST['bin'] ?? null),($_POST['process'] ?? null));
		createSigForm($false,'Particle Selection Results','Particle Selection Results',$results);
	} 
	
	exit;
}

?>
