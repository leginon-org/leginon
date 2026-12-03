<?php
/**
 *      The Leginon software is Copyright under xx
 *      Apache License, Version 2.0
 *      For terms of the license agreement
 *      see  http://leginon.org
 *
 *      Simple viewer to view a image using mrcmodule
 */

require_once "inc/particledata.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/viewer.inc";
require_once "inc/processing.inc";
require_once "inc/summarytables.inc";

// IF VALUES SUBMITTED, EVALUATE DATA
if (($_POST['process'] ?? null)) {
	runrotKerDenSOM();
} else {
	createrotKerDenSOMForm();
}

function createrotKerDenSOMForm($extra=false, $title='rotKerdenSOM.py Launcher', 
 $heading='Kernel Probability Density Estimator Self-Organizing Map Applied to Rotational Spectra') {
	// check if coming directly from a session
	$expId=($_GET['expId'] ?? null);
	$selectAlignId=($_GET['alignId'] ?? null);
	if ($expId){
		$sessionId=$expId;
		$projectId=getProjectId();
		$formAction=$_SERVER['PHP_SELF']."?expId=$expId";
	} else {
		$sessionId=($_POST['sessionId'] ?? null);
		$formAction=$_SERVER['PHP_SELF'];
		$projectId=getProjectId();
	}
	if ($selectAlignId)
		$formAction.="&alignId=$selectAlignId";

	// connect to particle database
	$particle = new particledata();
	$alignIds = $particle->getAlignStackIds($sessionId, true);
	$alignruns = ($alignIds) ? count($alignIds) : 0;
	$analysisIds = $particle->getAnalysisRuns($sessionId, $projectId, true);
	//foreach ($analysisIds as $analysisId)
	//	echo print_r($analysisId)."<br/><br/>\n";
	$analysisruns = ($analysisIds) ? count($analysisIds) : 0;

	$javascript = "<script src='../js/viewer.js'></script>\n";
	// javascript to switch the defaults based on the stack
	$javascript .= "<script>\n";
	$javascript .= "function switchDefaults(stackval) {\n";
	$javascript .= "	var stackArray = stackval.split('|--|');\n";
	// remove commas from number
	$javascript .= "	stackArray[3] = stackArray[3].replace(/\,/g,'');\n";
	$javascript .= "	document.viewerform.numpart.value = stackArray[3];\n";
	// set mask radius
	$javascript .= "	if (stackArray[1]) {\n";
	$javascript .= "		var maxmask = Math.floor(stackArray[2]*stackArray[1]/3);\n";
	$javascript .= "		document.viewerform.maskrad.value = maxmask;\n";
	$javascript .= "	}\n";
	$javascript .= "}\n";
	$javascript .= "</script>\n";

	$javascript .= writeJavaPopupFunctions('appion');	

	processing_header($title,$heading,$javascript);
	// write out errors, if any came up:
	if ($extra) {
		echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	}
  
	echo"
	   <FORM NAME='viewerform' method='POST' ACTION='$formAction'>\n";
	$sessiondata=getSessionList($projectId,$expId);
	$sessioninfo=$sessiondata['info'];
	$sessionpath=getBaseAppionPath($sessioninfo).'/align/';

	// set commit on by default when first loading page, else set
	$commitcheck = (($_POST['commit'] ?? null)=='on' || !($_POST['process'] ?? null)) ? 'checked' : '';
	// Set any existing parameters in form
	$sessionpathval = (($_POST['outdir'] ?? null)) ? ($_POST['outdir'] ?? null) : $sessionpath;
	while (file_exists($sessionpathval.'kerden'.($analysisruns+1)))
		$analysisruns += 1;
	$runnameval = (($_POST['runname'] ?? null)) ? ($_POST['runname'] ?? null) : 'kerden'.($analysisruns+1);
	$rundescrval = ($_POST['description'] ?? null);
	$xdim = (($_POST['xdim'] ?? null)) ? ($_POST['xdim'] ?? null) : '8';
	$ydim = (($_POST['ydim'] ?? null)) ? ($_POST['ydim'] ?? null) : '8';
	if ($selectAlignId)
		$numpart = (($_POST['numpart'] ?? null)) ? ($_POST['numpart'] ?? null) : $particle->getNumAlignStackParticles($selectAlignId);
	else
		$numpart = (($_POST['numpart'] ?? null)) ? ($_POST['numpart'] ?? null) : 0;

	$spectrainnerradius = (($_POST['spectrainnerradius'] ?? null)) ? ($_POST['spectrainnerradius'] ?? null) : '1';
	$spectraouterradius =  ($_POST['spectraouterradius'] ?? null);

	$initregulfact       = ($_POST['initregulfact'] ?? null)       ? ($_POST['initregulfact'] ?? null) : '1000';;
	$finalregulfact      = ($_POST['finalregulfact'] ?? null)      ? ($_POST['finalregulfact'] ?? null) : '200';;
	$incrementregulfact  = ($_POST['incrementregulfact'] ?? null)  ? ($_POST['incrementregulfact'] ?? null) : '5';;

	$spectralowharmonic  = ($_POST['spectralowharmonic'] ?? null)  ? ($_POST['spectralowharmonic'] ?? null) : '1';;
	$spectrahighharmonic = ($_POST['spectrahighharmonic'] ?? null) ? ($_POST['spectrahighharmonic'] ?? null) : '15';;

	echo"
	<table border='0' class='tableborder'>
	<tr>
		<td valign='top'>\n";
	echo "<table border='0' cellpadding='5'>\n";
	echo "<tr><td>\n";
	echo openRoundBorder();
	echo docpop('runid','<b>RotKerDenSOM Run Name:</b>');
	echo "<input type='text' name='runname' value='$runnameval'>\n";
	echo "<br />\n";
	echo "<br />\n";
	echo docpop('outdir','<b>Output Directory:</b>');
	echo "<br />\n";
	echo "<input type='text' name='outdir' value='$sessionpathval' size='38'>\n";
	echo "<br />\n";
	echo "<br />\n";
	echo docpop('descr','<b>Description of KerDen SOM:</b>');
	echo "<br />\n";
	echo "<textarea name='description' rows='3' cols='60'>$rundescrval</textarea>\n";
	echo closeRoundBorder();
	echo "</td>
		</tr>\n";
	echo "<tr>
			<td>\n";

	if ($selectAlignId) {
		$alignstack = $particle->getAlignStackParams($selectAlignId);
		// get pixel size and box size
		$apix = $alignstack['pixelsize'];
		if ($apix) {
			$mpix = $apix/1E10;
			$apixtxt=format_angstrom_number($mpix)."/pixel";
		}
		$boxsz = $alignstack['boxsize'];
		$totprtls=commafy($particle->getNumAlignStackParticles($selectAlignId));
		$stackval = "$selectAlignId|--|$apix|--|$boxsz|--|$totprtls";
		//echo $stackval;
		echo "<input type='hidden' name='stackid' value='$stackval'>\n";
		echo alignstacksummarytable($selectAlignId, true);
		$alignstack = $particle->getAlignStackParams($selectAlignId);
	} elseif ($alignIds) {
		echo "
		Aligned Stack:<br>
		<select name='stackid' onchange='switchDefaults(this.value)'>\n";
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
			echo "<OPTION VALUE='$alignid|--|$apix|--|$boxsz|--|$totprtls'";
			// select previously set prtl on resubmit
			if ($stackidval==$alignid) echo " SELECTED";
			echo ">$alignid: $runname ($totprtls prtls,";
			if ($mpix) echo " $apixtxt,";
			echo " $boxsz pixels)</OPTION>\n";
		}
		echo "</SELECT>\n";
	} else {
		echo"
		<FONT COLOR='RED'><B>No Aligned Stacks for this Session</B></FONT>\n";
	}

	echo "</TD></tr>\n";
	echo "</table>\n";
	echo "</TD>\n";
	echo "<TD CLASS='tablebg'>\n";
	echo "  <TABLE CELLPADDING='5' BORDER='0'>\n";
	echo "  <TR><TD VALIGN='TOP'>\n";

	echo docpop('griddim','Grid Dimensions:');
	echo "<br/>\n";
	echo "<table border='0'><tr><td>\n";
	echo "<INPUT TYPE='text' NAME='xdim' VALUE='$xdim' SIZE='1'>\n";
	echo "</td><td>\n";
	echo "<font size='+2'>X</font>\n";
	echo "</td><td>\n";
	echo "<INPUT TYPE='text' NAME='ydim' VALUE='$ydim' SIZE='1'>\n";
	echo "</td></tr></table>\n";
	echo "<br/>\n";

	echo docpop('roi','Region Of Interest:'); 
	echo "<br/>\n";
	echo "<INPUT TYPE='text' NAME='spectrainnerradius' VALUE='$spectrainnerradius' SIZE='3'>\n";
	echo docpop('spectrainnerradius','inner radius (pixels)'); 
	echo "<INPUT TYPE='text' NAME='spectraouterradius' VALUE='$spectraouterradius' SIZE='3'>\n";
	echo docpop('spectraouterradius','outter radius (pixels)');
	echo "<br/>\n";
	echo "<br/>\n";

	echo docpop('EO','Expert Options Below (defaults are usually OK):'); 
	echo "<br/><br/>\n";

	echo "<INPUT TYPE='text' NAME='numpart' VALUE='$numpart' SIZE='5'>\n";
	echo docpop('numpart','Number of particles to use');
	echo "<br/>\n";

	echo docpop('symmetryrange','Symmetry Range'); 
	echo "<br/>\n";
	echo "<INPUT TYPE='text' NAME='spectralowharmonic' VALUE='$spectralowharmonic' SIZE='3'>\n";
	echo docpop('spectralowharmonic','lower harmonic'); 
	echo "<INPUT TYPE='text' NAME='spectrahighharmonic' VALUE='$spectrahighharmonic' SIZE='3'>\n";
	echo docpop('spectrahighharmonic','higher harmonic');
	echo "<br/>\n";

	echo docpop('smoothnessfactor','Smoothness factor:'); 
	echo "<br/>\n";

	echo "<INPUT TYPE='text' NAME='initregulfact' VALUE='$initregulfact' SIZE='3'>\n";
	echo docpop('initregulfact','initial value '); 
	echo "<INPUT TYPE='text' NAME='finalregulfact' VALUE='$finalregulfact' SIZE='3'>\n";
	echo docpop('finalregulfact','final value');
	echo "<INPUT TYPE='text' NAME='incrementregulfact' VALUE='$incrementregulfact' SIZE='3'>\n";
	echo docpop('incrementregulfact','increment');
	echo "<br/>\n";
	echo "<br/>\n";

	echo "<INPUT TYPE='checkbox' NAME='commit' $commitcheck>\n";
	echo docpop('commit','<B>Commit to Database</B>');
	echo "<br/>\n";
	echo "<br/>\n";

	echo "  </td>\n";
	echo "  </tr>\n";
	echo "</table>\n";
	echo "</TD>\n";
	echo "</tr>\n";
	echo "<TR>\n";
	echo "	<TD COLSPAN='2' ALIGN='CENTER'>\n";
	echo "	<hr />\n";
	echo getSubmitForm("Run KerDen SOM");
	echo "  </td>\n";
	echo "</tr>\n";
	echo "</table>\n";
	echo "</form>\n";
	// first time loading page, set defaults:
	if (!($_POST['process'] ?? null)) {
		echo "<script>switchDefaults(document.viewerform.stackid.options[0].value);</script>\n";
	}

	echo referenceBox("A Novel Neural Network Technique for Analysis and Classification of EM Single-Particle Images", 2001, "A. Pascual-Montano, L. E. Donate, M. Valle, M. Bárcena, R. D. Pascual-Marqui, J. M. Carazo", "J Struct Biol.", 133, '2/3', 11472094, false, false, "img/xmipp_logo.png");

	processing_footer();
	exit;
}

function runrotKerDenSOM() {
	/* *******************
	PART 1: Get variables
	******************** */
	$expId=($_GET['expId'] ?? null);
	$runname=($_POST['runname'] ?? null);
	$outdir=($_POST['outdir'] ?? null);
	$stackval=($_POST['stackid'] ?? null);
	list($stackid,$apix,$boxsz,$totpart) = preg_split('%\|--\|%',$stackval);
	$xdim=($_POST['xdim'] ?? null);
	$ydim=($_POST['ydim'] ?? null);
	$numpart=($_POST['numpart'] ?? null);

	$spectrainnerradius=($_POST['spectrainnerradius'] ?? null);
	$spectraouterradius=($_POST['spectraouterradius'] ?? null);

	$initregulfact       = ($_POST['initregulfact'] ?? null);
	$finalregulfact      = ($_POST['finalregulfact'] ?? null);
	$incrementregulfact  = ($_POST['incrementregulfact'] ?? null);

	$spectralowharmonic  = ($_POST['spectralowharmonic'] ?? null);
	$spectrahighharmonic = ($_POST['spectrahighharmonic'] ?? null);
	
	$commit = (($_POST['commit'] ?? null)=="on") ? '--commit' : '';
	$description=($_POST['description'] ?? null);
	
	/* *******************
	PART 2: Check for conflicts, if there is an error display the form again
	******************** */
	//make sure a session was selected
	if (!$description)
		createrotKerDenSOMForm("<B>ERROR:</B> Enter a brief description of the particles to be aligned");

	//make sure a stack was selected
	if (!$stackid)
		createrotKerDenSOMForm("<B>ERROR:</B> No stack selected");

	if ($numpart < 4)
		createrotKerDenSOMForm("<B>ERROR:</B> Must have more than 4 particles");
	if ($spectrainnerradius <1) 
		createrotKerDenSOMForm("<B>ERROR:</B> inner radius must be a positive number");
	if ($spectraouterradius <1) 
		createrotKerDenSOMForm("<B>ERROR:</B> outter radius must be a positive number");
	if ($spectraouterradius < $spectrainnerradius) 
		createrotKerDenSOMForm("<B>ERROR:</B> outter radius must be greater than inner radius");
	
	if ($xdim > 15 || $ydim > 15)
		createrotKerDenSOMForm("<B>ERROR:</B> Dimensions must be less than 16");

	// check particle radii
	$particle = new particledata();
	$stackparams=$particle->getAlignStackParams($stackid);
	$boxrad = $stackparams['pixelsize'] * $stackparams['boxsize'];
	if ($maskrad > $boxrad)
		createrotKerDenSOMForm("<b>ERROR:</b> Mask radius too large! $maskrad > $boxrad ".print_r($stackparams));

	// make sure outdir ends with '/' and append run name
	if (substr($outdir,-1,1)!='/') $outdir.='/';
	$rundir = $outdir.$runname;

	/* *******************
	PART 3: Create program command
	******************** */
	/*./rotKerdenSOM.py --projectid=237 --rundir=/ami/data00/appion/09jul20b/align/rotkerden2 
	--description="ty" --runname=rotkerden1 --alignid=3 --xdim=5 
	--ydim=5 --numpart=1000 --commit --spectrainnerradius  14 --spectraouterradius 18; 
	*/
	$command ="rotKerdenSOM.py ";
	$command.="--projectid=".getProjectId()." ";
	$command.="--rundir=$rundir ";
	$command.="--description=\"$description\" ";
	$command.="--runname=$runname ";
	$command.="--alignid=$stackid ";
	$command.="--xdim=$xdim ";
	$command.="--ydim=$ydim ";
	$command.="--numpart=$numpart ";

	$command.="--spectrainnerradius=$spectrainnerradius ";
	$command.="--spectraouterradius=$spectraouterradius ";
	if ($initregulfact)
		$command.="--initregulfact=$initregulfact ";
	if ($finalregulfact)
		$command.="--finalregulfact=$finalregulfact ";
	if ($incrementregulfact)
		$command.="--incrementregulfact=$incrementregulfact ";

	if ($spectralowharmonic)
		$command.="--spectralowharmonic=$spectralowharmonic ";
	if ($spectrahighharmonic)
		$command.="--spectrahighharmonic=$spectrahighharmonic ";

	if ($commit)
		$command.="--commit ";
	else
		$command.="--no-commit ";

	/* *******************
	PART 4: Create header info, i.e., references
	******************** */
	$headinfo .= referenceBox("A Novel Neural Network Technique for Analysis and Classification of EM Single-Particle Images", 2001, "A. Pascual-Montano, L. E. Donate, M. Valle, M. Bárcena, R. D. Pascual-Marqui, J. M. Carazo", "J Struct Biol.", 133, '2/3', 11472094, false, false, "img/xmipp_logo.png");
	
	/* *******************
	PART 5: Show or Run Command
	******************** */
	// submit command
	$errors = showOrSubmitCommand($command, $headinfo, 'alignanalysis', $nproc);

	// if error display them
	if ($errors)
		createrotKerDenSOMForm("<b>ERROR:</b> $errors");
}
?>

