<?php
/**
 *      The Leginon software is Copyright 2007
 *      Apache License, Version 2.0
 *      For terms of the license agreement
 *      see  http://leginon.org
 *
 *      Create an IMAGIC Reclassification Job initiating a 3d0 model generation
 */

require_once "inc/particledata.inc";
require_once "inc/processing.inc";
require_once "inc/leginon.inc";
require_once "inc/viewer.inc";
require_once "inc/project.inc";
require_once "inc/summarytables.inc";

// check for errors in submission form
if (($_POST['process'] ?? null)) {
	if (!($_POST['alignid'] ?? null)) jobform("error: no aligned stack specified");
	if (!is_numeric(($_POST['numiters'] ?? null))) jobform("error: number of MSA iterations not specified");
	if (!is_numeric(($_POST['overcorrection'] ?? null))) jobform("error: MSA overcorrection factor not specified");
	if (!is_numeric(($_POST['mask_radius'] ?? null))) jobform("error: mask radius not specified");
	if (!is_numeric(($_POST['mask_dropoff'] ?? null))) jobform("error: mask dropoff not specified");
	if (!($_POST['MSAdistance'] ?? null)) jobform("error: method of calculating MSA distance not specified");
	runImagicMSA();
}
else jobform();


function jobform($extra=false)	{

	$javafunc .= writeJavaPopupFunctions('appion');
	
	$particle = new particledata();
	
	// get session info
	$expId=($_GET['expId'] ?? null);
	$projectId=getProjectId();
	$alignId=($_GET['alignId'] ?? null);
	$sessiondata=getSessionList($projectId,$expId);
	$sessioninfo=$sessiondata['info'];
	$sessionpath=getBaseAppionPath($sessioninfo).'/align/';

	// connect to particle database
		$particle = new particledata();
		$alignIds = $particle->getAlignStackIds($expId, true);
		$analysisIds = $particle->getAnalysisRuns($expId, $projectId, true);
		$analysisruns=count($analysisIds);
		$analysisruns = ($analysisIds) ? count($analysisIds) : 0;

	processing_header("IMAGIC Classification (MSA)","IMAGIC Classification (MSA)",$javafunc);

	// write out errors, if any came up:
	if ($extra) echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	
	// set commit on by default when first loading page, else set
	$commitcheck = (($_POST['commit'] ?? null)=='on' || !($_POST['process'] ?? null)) ? 'checked' : '';
	// Set any existing parameters in form
        $sessionpathval = (($_POST['outdir'] ?? null)) ? ($_POST['outdir'] ?? null) : $sessionpath;
	while ((file_exists($sessionpathval.'coran'.($analysisruns+1))) || (file_exists($sessionpathval.'imagicmsa'.($analysisruns+1))))
                $analysisruns += 1;
	$runname = (($_POST['runname'] ?? null)) ? ($_POST['runname'] ?? null) : 'imagicmsa'.($analysisruns+1);
	$description = (($_POST['description'] ?? null)) ? ($_POST['description'] ?? null) : '';
//	$alignidval = $_POST['alignid'];
	$outdir = (($_POST['outdir'] ?? null)) ? ($_POST['outdir'] ?? null) : $sessionpath;
	$bin = (($_POST['bin'] ?? null)) ? ($_POST['bin'] ?? null) : '1';
	$numpart = (($_POST['numpart'] ?? null)) ? ($_POST['numpart'] ?? null) : '3000';
	$lowpass = (($_POST['lowpass'] ?? null)) ? ($_POST['lowpass'] ?? null) : '5';
	$highpass = (($_POST['highpass'] ?? null)) ? ($_POST['highpass'] ?? null) : '600';
	$mask_radius = (($_POST['mask_radius'] ?? null)) ? ($_POST['mask_radius'] ?? null) : '0.9';	
	$mask_dropoff = (($_POST['mask_dropoff'] ?? null)) ? ($_POST['mask_dropoff'] ?? null) : '0.1';
	$MSAdistance = (($_POST['MSAdistance'] ?? null)) ? ($_POST['MSAdistance'] ?? null) : 'modulation';
	$numiters = (($_POST['numiters'] ?? null)) ? ($_POST['numiters'] ?? null) : '50';
	$overcorrection = (($_POST['overcorrection'] ?? null)) ? ($_POST['overcorrection'] ?? null) : '0.8';
	
	echo "<form name='viewerform' method='POST' action='$formaction'>\n";

	echo"
	<table border='0' class='tableborder'>
	<TR>
		<TD valign='top'>\n";
	echo "<table border='0' cellpadding='5'>\n";
	echo "<TR><td>\n";
	echo openRoundBorder();
	echo docpop('runname','<b>MSA Run Name:</b>');
	echo "<input type='text' name='runname' value='$runname'>\n";
	echo "<br>\n";
	echo "<br>\n";
	echo docpop('outdir','<b>Output Directory:</b>');
	echo "<br>\n";
	echo "<input type='text' name='outdir' value='$outdir' size='38'>\n";
	echo "<br>\n";
	echo "<br>\n";
	echo docpop('descr','<b>Description of IMAGIC MSA run:</b>');
	echo "<br>\n";
	echo "<textarea name='description' rows='3' cols='36'>$description</textarea>\n";
	echo closeRoundBorder();
	echo "</TD></tr><TR>\n";
	echo "<TD VALIGN='TOP'>\n";

	if ($alignId) {
		echo "<input type='hidden' name='alignid' value='$alignId'>\n";
		echo alignstacksummarytable($alignId, true);
		$alignstack = $particle->getAlignStackParams($alignId);
		$defaultmaskrad = (int) ($alignstack['boxsize']/2-2)*$alignstack['pixelsize'];
	} elseif ($alignIds) {
		echo "
		Aligned Stack:<br>
		<select name='alignid' onchange='switchDefaults(this.value)'>\n";
		foreach ($alignIds as $alignarray) {
			$alignid = $alignarray['alignstackid'];
			$alignstack = $particle->getAlignStackParams($alignid);

			// get pixel size and box size
			$apix = $alignstack['pixelsize'];
			if ($apix) {
				$mpix = $apix/1E10;
				$apixtxt=format_angstrom_number($mpix)."/pixel";
			}
			$boxsz = $alignstack['boxsize'];
			//handle multiple runs in stack
			$runname=$alignstack['runname'];
			$totprtls=commafy($particle->getNumAlignStackParticles($alignid));
			echo "<OPTION VALUE='$alignid|~~|$apix|~~|$boxsz|~~|$totprtls'";
			// select previously set prtl on resubmit
			if ($alignidval==$alignid) echo " SELECTED";
			echo ">$alignid: $runname ($totprtls prtls,";
			if ($mpix) echo " $apixtxt,";
			echo " $boxsz pixels)</OPTION>\n";
		}
		echo "</SELECT>\n";
	} else {
		echo"
		<FONT COLOR='RED'><B>No Aligned Stacks for this Session</B></FONT>\n";
	}


	echo "</TD></tr><TR>\n";
	echo "<TD VALIGN='TOP'>\n";

	echo "</TD></tr>\n";
	
	// rest of the params
	echo "<TR>";
	echo "    <TD VALIGN='TOP'>\n";
	echo "<INPUT TYPE='checkbox' NAME='commit' $commitcheck>\n";
	echo docpop('commit','<B>Commit to Database</B>');
	echo "<br>";
	// number of processors defaulted to 8
	$nproc = (($_POST['nproc'] ?? null)) ? ($_POST['nproc'] ?? null) : 8;
	echo "<INPUT TYPE='text' SIZE='5' NAME='nproc' VALUE=$nproc> Number of Processors";
	echo "<br></TD></tr>\n</table>\n";
	echo "</TD>\n";
	echo "<TD CLASS='tablebg'>\n";
	echo "  <TABLE CELLPADDING='5' BORDER='0'>\n";
	echo "  <TR><TD VALIGN='TOP'>\n";
	echo "<b>Particle-specific Radii (in &Aring;ngstroms)</b>\n";
	echo "<br>\n";
	if  (!$apix) {
        	echo "<font color='#DD3333' size='-2'>WARNING: These values will not be checked!<br />\n";
		echo "Make sure you are within the limitations of the box size</font><br />\n";
	}
	echo "<INPUT TYPE='text' NAME='lowpass' SIZE='4' VALUE='$lowpass'>\n";
	echo docpop('lpval','Low Pass Filter Radius');
	echo "<font size='-2'>(&Aring;ngstroms, 0=off)</font>\n";
	echo "<br>\n";

	echo "<INPUT TYPE='text' NAME='highpass' SIZE='4' VALUE='$highpass'>\n";
	echo docpop('hpval','High Pass Filter Radius');
	echo "<font size='-2'>(&Aring;ngstroms, 0=off)</font>\n";
	echo "<br>\n";

	echo "<INPUT TYPE='text' NAME='bin' VALUE='$bin' SIZE='4'>\n";
	echo docpop('norefbin','Particle binning');
	echo "<br>\n";
	
	echo "<INPUT TYPE='text' NAME='mask_radius' VALUE='$mask_radius' SIZE='4'>\n";
	echo docpop('mask_radius', 'Mask Radius');
	echo "<br>\n";

	echo "<INPUT TYPE='text' NAME='mask_dropoff' VALUE='$mask_dropoff' SIZE='4'>\n";
	echo docpop('mask_dropoff', 'Mask Drop-off');
	echo "<br>\n";
	echo "<br>\n";
	
	echo "<b>Multivariate Statistical Analysis Parameters</b>\n";
	echo "<br>\n";
	
	// specify selection (modulation, euclidean, chisquare)
	echo docpop('MSAdistance', 'MSA distance criteria');
	echo "<br>\n";
	echo "<SELECT name='MSAdistance'>";
	echo "<OPTION VALUE='modulation'>Modulation</OPTION>";
	echo "<OPTION VALUE='euclidian'>Euclidian Distance</OPTION>";
	echo "<OPTION VALUE='chisquare'>Chi-Square</OPTION>";
	echo "</SELECT><br>";
	
	
	
	echo "<INPUT TYPE='text' NAME='numiters' VALUE='$numiters' SIZE='4'>\n";
	echo docpop('numiters', 'Number of MSA Iterations');
	echo "<br>";
	
	echo "<INPUT TYPE='text' NAME='overcorrection' VALUE='$overcorrection' SIZE='4'>\n";
	echo docpop('overcorrection', 'Overcorrection Factor for MSA');
	echo "<br>";
	
	echo "  </TD>\n";
	echo "  </tr>\n";
	echo "</table>\n";
	echo "</TD>\n";
	echo "</tr>\n";
	echo "<TR>\n";
	echo "	<TD COLSPAN='2' ALIGN='CENTER'>\n";
	echo "	<hr>\n";
	echo getSubmitForm("run imagic");
	echo "  </td>\n";
	echo "</tr>\n";
	echo "</table>\n";
	echo "</form>\n";
	// first time loading page, set defaults:
	if (!($_POST['process'] ?? null)) {
		echo "<script>switchDefaults(document.viewerform.stackid.options[0].value);</script>\n";
	}
	
	echo imagicRef();

	processing_footer();
	exit;
	
	
}

function runImagicMSA($extra=false)	{
	$expId=($_GET['expId'] ?? null);
	$projectId=getProjectId();
	$stackvalues=($_POST['alignid'] ?? null);
	$highpass=($_POST['highpass'] ?? null);
	$lowpass=($_POST['lowpass'] ?? null);
	$bin=($_POST['bin'] ?? null);
	$mask_radius=($_POST['mask_radius'] ?? null);
	$mask_dropoff=($_POST['mask_dropoff'] ?? null);
	$numiters=($_POST['numiters'] ?? null);
	$MSAdistance=($_POST['MSAdistance'] ?? null);
	$overcorrection=($_POST['overcorrection'] ?? null);
	$description=($_POST['description'] ?? null);
	$commit = (($_POST['commit'] ?? null)=="on") ? '--commit' : '';
	$nproc = ($_POST['nproc'] ?? null);
	$user = ($_SESSION['username'] ?? null);
	$pass = ($_SESSION['password'] ?? null);
	
	// get stack id, apix, box size, and total particles from input
	list($alignid,$apix,$boxsize,$totpartls) = preg_split('%\|~~\|%',$stackvalues);

	// create python command for executing imagic job file	
	$command = "imagicMSA.py";
	$command.= " --projectid=".getProjectId();
	$command.= " --alignid=$alignid";
	if ($lowpass && $lowpass!=0) $command.= " --lpfilt=$lowpass";
	if ($highpass && $highpass!=0) $command.= " --hpfilt=$highpass";
	if ($mask_radius) $command.= " --mask_radius=$mask_radius";
	if ($mask_dropoff) $command.= " --mask_dropoff=$mask_dropoff";
	if ($bin) $command.= " --bin=$bin";
	$command.= " --numiters=$numiters";
	$command.= " --MSAdistance=$MSAdistance";
	$command.= " --overcorrection=$overcorrection";
	$command.= " --description=\"$description\"";
	$command.=" --nproc=$nproc";
	if ($commit) $command.= " --commit";
	else $command.=" --no-commit";

	// Add reference to top of the page
	$headinfo .= imagicRef();

	// submit command
	$errors = showOrSubmitCommand($command, $headinfo, 'alignanalysis', $nproc);

	// if error display them
	if ($errors)
		jobform($errors);
	exit;

}
?>
