<?php
/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 *
 *	Display results for each iteration of a refinement
 */

require_once "inc/particledata.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/viewer.inc";
require_once "inc/processing.inc";
  
// --- check if reconstruction is specified

if (($_POST['process'] ?? null)) {
	/* *******************
	PART 1: Get variables
	******************** */
	$reconId=($_GET['reconId'] ?? null);
	$refId=($_GET['refId'] ?? null);
	$iter=($_GET['iter'] ?? null);
	$mask=($_POST['mask'] ?? null);
	$hard=($_POST['hard'] ?? null);
	$sigma=($_POST['sigma'] ?? null);
	$avgjump=($_POST['avgjump'] ?? null);
	$stackname=($_POST['avgname'] ?? null);
	$bpname=($_POST['bpname'] ?? null);
	$zoom=($_POST['zoom'] ?? null);
	$mass=($_POST['mass'] ?? null);

	/* *******************
	PART 2: Check for conflicts, if there is an error display the form again
	******************** */
	if (!$stackname) createform('<b>ERROR:</b> Enter a name for new class average stack file');
	if (!$bpname) createform('<b>ERROR:</b> Enter a name for new 3d density file');
	if (!$mask) createform('<b>ERROR:</b> Enter a mask radius');
	if (!$hard) createform('<b>ERROR:</b> Enter a hard value');
	if ($avgjump=='') createform('<B>ERROR:</b> Enter a median euler jump');
	if (!$zoom) createform('<b>ERROR:</b> Enter a zoom value for snapshot');
	if (!$mass) createform('<b>ERROR:</b> Enter the estimated mass for the density');

	/* *******************
	PART 3: Create program command
	******************** */
	$command = "makegoodaverages.py ";
	$command.= "--reconid=$reconId ";
	$command.= "--iter=$iter ";
	$command.= "--mask=$mask ";
	$command.= "--hard=$hard ";
	$command.= "--stackname=$stackname ";
	$command.= "--make3d=$bpname ";
	$command.= "--zoom=$zoom ";
	$command.= "--mass=$mass ";
	if ($avgjump != '') $command.= "--avgjump=$avgjump ";
	if ($sigma) $command.= "--sigma=$sigma ";
	if (($_POST['commit'] ?? null)!='on') $command.= "--no-commit ";
	$command.= "--eotest ";

	/* *******************
	PART 4: Create header info, i.e., references
	******************** */
	// Add reference to top of the page
	$headinfo .= appionRef(); // main appion ref

	/* *******************
	PART 5: Show or Run Command
	******************** */
	// submit command
	$errors = showOrSubmitCommand($command, $headinfo, 'makegoodavg', $nproc);
	// if error display them
	if ($errors)
		createform($errors);
	exit;
}

else createform();

function createform($extra=False) {
	$expId = ($_GET['expId'] ?? null);
	$reconId = ($_GET['reconId'] ?? null);
	$refId = ($_GET['refId'] ?? null);
	$iter = ($_GET['iter'] ?? null);

	$javascript=writeJavaPopupFunctions('appion');

	processing_header("Remove Eulers Jumpers", "Remove Euler Jumpers",$javascript);

	// write out errors, if any came up:
	if ($extra) echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
		
	$particle = new particledata();
	$refinfo = $particle->getRefinementRunInfo($reconId);
	// get iteration parameters for specified iteration:
	$paraminfo = $particle->getParamsFromRefinementDataId($refId);
	// print_r($paraminfo);
	$runname = getTimestring();
	$runname = "refine".$refId."_".$runname;

	$mask=(($_POST['mask'] ?? null)) ? ($_POST['mask'] ?? null) : $paraminfo['mask'];
	$hard=(($_POST['hard'] ?? null)) ? ($_POST['hard'] ?? null) : $paraminfo['EMAN_hard'];
	$sigma=(($_POST['sigma'] ?? null)) ? ($_POST['sigma'] ?? null) : '';
	$avgjump=(($_POST['avgjump'] ?? null)) ? ($_POST['avgjump'] ?? null) : '0';
	$avgname=(($_POST['avgname'] ?? null)) ? ($_POST['avgname'] ?? null) : 'goodavgs.hed';
	$bpname=(($_POST['bpname'] ?? null)) ? ($_POST['bpname'] ?? null) : 'threed.mrc';
	$runname=(($_POST['runname'] ?? null)) ? ($_POST['runname'] ?? null) : $runname;
	$outdir=(($_POST['outdir'] ?? null)) ? ($_POST['outdir'] ?? null) : $refinfo['path'].'/eulers';
	$zoom=(($_POST['zoom'] ?? null)) ? ($_POST['zoom'] ?? null) : '';
	$mass=(($_POST['mass'] ?? null)) ? ($_POST['mass'] ?? null) : '';
	$commitcheck = (($_POST['commit'] ?? null)=='on' || !($_POST['process'] ?? null)) ? 'checked' : '';

	echo "<FORM NAME='postproc' METHOD='POST' ACTION='$formAction'>\n";
	echo "<TABLE cellpadding='5' BORDER=3 CLASS=tableborder>\n";
	echo "<TR>\n";
	echo "  <TD VALIGN='TOP'>\n";
	echo docpop('runname','Run Name:');
	echo "<br />\n";
	echo "  <input type='text' name='runname' size='25' value='$runname'>\n";
	echo "	<br />\n";
	echo "	New classes stack file name:<br />\n";
	echo "  <input type='text' name='avgname' size='25' value='$avgname'>\n";
	echo "	<br />\n";
	echo "	New 3d density file name:<br />\n";
	echo "  <input type='text' name='bpname' size='25' value='$bpname'>\n";
	echo "	<br />\n";
	echo docpop('outdir','Output directory:');
	echo "<br />\n";
	echo "  <input type='text' name='outdir' size='63' value='$outdir'>\n";
	echo " 	</td>\n";
	echo "</tr>\n";
	echo "<tr>\n";
	echo "	<td class='tablebg'>\n";
	echo "  <input type='text' name='sigma' size='4' value='$sigma'>\n";
	echo docpop('sigma',"keep sigma level");
	echo " 	<br />\n";
	echo " 	<input type='text' name='avgjump' size='4' value='$avgjump'>\n";
	echo docpop('keepavg',"average jump");
	echo " 	<br />\n";
	echo " 	<input type='text' name='mask' size='4' value='$mask'>\n";
	echo docpop('mask','mask radius (in pixels)');
	echo " 	<br />\n";
	echo " 	<input type='text' name='hard' size='4' value='$hard'>\n";
	echo docpop('hard','hard value for back projection');
	echo " 	<br><br>\n";
	echo "  For snapshot images:<br>\n";
	echo "<input type='text' name='mass' value='$mass' size='4'> Mass (in kDa)<br>\n";
	echo "<input type='text' name='zoom' value='$zoom' size='4'> ";
	echo docpop('snapzoom','Zoom');
	echo "  <br>\n";
	echo " 	<input type='checkbox' name='commit' $commitcheck>\n";
	echo docpop('commit',"Commit to Database");
	echo " 	</td>\n";
	echo "</tr>\n";
	echo "<tr>\n";
	echo "	<td>\n";
	echo "  <center>\n";
	echo getSubmitForm("Create new class averages");
	echo "  </center>\n";
	echo "	</td>\n";
	echo "</tr>\n";
	echo "</table>\n";
	echo "</FORM>\n";

	echo appionRef();

	processing_footer();
	exit();
}
?>
