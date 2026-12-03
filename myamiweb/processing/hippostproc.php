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
require_once "inc/summarytables.inc";
require_once "inc/appionloop.inc";
require_once "inc/cluster.inc";
require_once "../inc/path.inc";

// --- check if reconstruction is specified

if ($_POST['process'] ?? null) {
	runPostProc();
} else {
	createform();
}

function createform($extra=False) {
	$expId = ($_GET['expId'] ?? null);
	$refIterId = ($_GET['refineIter'] ?? null);

	// Get the appionlib directory to load the amplitude file from "data" directory
	// It does not matter which processing host we use
	// since they all have the same "data" directory
	$processhosts = (array)getHosts();
	$cluster = new Cluster( $processhosts[0]["host"] ?? null );
	$appionlibdir = $cluster->getAppionLibDir();
	$modelid = null; // never set here

	$particle = new particledata();

	$info = $particle->getHipInfoFromRefinementId($refIterId);
	#var_dump($info);
	$stackid = ($info['REF|ApStackData|stack'] ?? null);
	$apix = ($particle->getStackPixelSizeFromStackId($stackid))*1e10;

	$refineIterParams = $particle->getParamsFromRefinementDataId($refIterId);
	$symid =($refineIterParams['REF|ApSymmetryData|symmetry'] ?? null);
	$defmask = ($refineIterParams['mask'] ?? null) ? floor(($refineIterParams['mask'] ?? null)*$apix) : '';
	$defimask = ($refineIterParams['imask'] ?? null) ? ceil(($refineIterParams['imask'] ?? null)*$apix) : '';

	$javascript="<script src='../js/viewer.js'></script>
	</script>\n";
	$javascript .= writeJavaPopupFunctions('appion');

	processing_header("Post Process Reconstructed Density", "Post Process Reconstructed Density", $javascript);

	// write out errors, if any came up:
	if ($extra) echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";

	// get symmetry of initial model if no symmetry saved for iteration
	if (!$symid) {
		$modeldata = $particle->getInitModelInfo($modelid);
		$symid = ($modeldata['REF|ApSymmetryData|symmetry'] ?? null);
	}
	$symdata = $particle->getSymInfo($symid);
	$symname = ($symdata['eman_name'] ?? null);
	$fscres = $particle->getResolutionInfo(($info['REF|ApResolutionData|resolution'] ?? null));
	$halfres = ($fscres) ? sprintf("%.2f",$fscres['half']) : "None" ;
	$rmeas = $particle->getRMeasureInfo(($info['REF|ApRMeasureData|rMeasure'] ?? null));
	$rmeasureres = ($rmeas) ? sprintf("%.2f",$rmeas['rMeasure']) : "None" ;
	$densityfile = ($info['volumeDensity'] ?? null);
	$outdir = ($info['path'] ?? null)."/postproc";
	$formAction=$_SERVER['PHP_SELF']."?expId=$expId&refineIter=$refIterId";

	$amplist = array();

	// runname is generated from density
	$timestr = getTimestring();
	$densityroot = substr($densityname ?? '', 0, -4);
	$runname = $timestr;
	$runname = "refine".$refIterId."_".$runname;
	
	$outdir = ($_POST['outdir'] ?? null) ?: $outdir;
	$runname=($_POST['runname'] ?? null) ?: $runname;
	$lpval=($_POST['lp'] ?? null) ?: (is_numeric($halfres) ? round($halfres*0.5,2) : 0);
	$maskval=($_POST['mask'] ?? null) ?: $defmask;
	$imaskval=($_POST['imask'] ?? null) ?: $defimask;
	$yflipcheck=(($_POST['yflip'] ?? null)=='on') ? 'checked' : '';
	$invertcheck=(($_POST['invert'] ?? null)=='on') ? 'checked' : '';
	$vipercheck=(($_POST['viper'] ?? null)=='on') ? 'checked' : '';
	$normcheck=(($_POST['norm'] ?? null)=='on' || !($_POST['run'] ?? null)) ? 'checked' : '';
	$bfactorcheck=(($_POST['bfactor'] ?? null)=='on') ? 'checked' : '';
	$lrdwcheck=(($_POST['lrdw'] ?? null)=='on') ? 'checked' : '';

	$res = ($_POST['res'] ?? null) ?: (is_numeric($halfres) ? round($halfres,2) : null);
	$maxfilt = ($_POST['maxfilt'] ?? null) ?: '';
	$contour = ($_POST['contour'] ?? null) ?: '2.0';
	$mass = ($_POST['mass'] ?? null) ?: '';
	$zoom = ($_POST['zoom'] ?? null) ?: '1.0';
	$median = ($_POST['median'] ?? null) ?: '2';

	// manually create list of the amplitude adjustment files
	$amplist[0]['name']="ampcor5.spi";
	$amplist[0]['maxfilt']=4.6;
	$amplist[0]['src']="GroEL SAXS data";
	$amplist[1]['name']="ampcorRNAvirus5.spi";
	$amplist[1]['maxfilt']=4.808;
	$amplist[1]['src']="Wild type CCMV Virus SAXS data collected by Kelly Lee (closed form, RNA-filled)";
	$amplist[2]['name']="ampcor8.spi";
	$amplist[2]['maxfilt']=7.854;
	$amplist[2]['src']="Experimental X-ray curve, smoothed by Dmitri Svergun";
	$amplist[3]['name']="ampcor11.spi";
	$amplist[3]['maxfilt']=11.519;
	$amplist[3]['src']="Experimental X-ray curve, smoothed by Dmitri Svergun";
	echo "<form name='postproc' method='post' action='$formAction'>\n";
	echo "<input type='hidden' name='densityname' value='".($info['volumeDensity'] ?? null)."'>";

	echo "<table class='tableborder' border='1' cellpadding='5'>\n";
	echo "<tr><td>\n";

	echo docpop('runname','Run Name:');
	echo "<br/>\n";
	echo "  <input type='text' name='runname' size='25' value='$runname'>\n";
	echo "<br/><br/>\n";

	echo docpop('outdir','Output directory:');
	echo "<br/>\n";
	echo "<input type='text' name='outdir' value='$outdir' size='40'>\n";
	echo "<br/><br/>\n";

	echo "</td></tr>\n";
	echo "</table>\n";
	echo "<br/>\n";

	echo "Density File: $densityfile<br/>\n";
	echo "Pixel Size: ".round($apix,2)." &Aring/pixel<br/>\n";
	echo "<br/>\n";

	echo "<h4>Reported Resolution:</h4>\n";
	echo "FSC&frac12;: $halfres &Aring<br/>\n";
	echo "Rmeasure: $rmeasureres &Aring<br/>\n";
	echo "<br/>\n";

	echo "<table class='tableborder' border='1' width='600'>\n";
	// B-factor sharpening
	echo "<tr><td colspan='2'>\n";
	echo "<h3>B-factor sharpening:</h3>\n";
	echo "</td></tr>\n";
	echo "<tr><td>&nbsp;</td><td>\n";
	echo "<input type='checkbox' name='bfactor' $bfactorcheck>Apply sharpening "
		."using automated b-factor determination from FSC curve\n";
	echo "(<a href='http://www.ual.es/~jjfdez/SW/embfactor.html'>"
		."description&nbsp;<img src='img/external.png' border='0'></a>)\n";
	echo "</td></tr>\n";

	// Low res down weighting
	echo "<tr><td colspan='2'>\n";
	echo "<h3>Low resolution down weighting (LRDW):</h3>\n";
	echo "</td></tr>\n";
	echo "<tr><td>&nbsp;</td><td>\n";
	echo "<input type='checkbox' name='lrdw' $lrdwcheck>Down weight "
		."low resolution layer lines to increase high resolution contributions "
		."(for Helical Data only) \n";
	echo "<br/>\n";
	$resol = ($_POST['resol'] ?? null); // was never set in the form (keeps a posted value)
	echo "<input type'text' name='resol' value='$resol' size='4'>\n";
	echo docpop('resol','Resolution cutoff (&Aring)');
	echo "<br/>\n";
	$ampx = ($_POST['ampx'] ?? null);
	echo "<input type'text' name='ampx' value='$ampx' size='4'>\n";
	echo docpop('ampx','Amplitude scaling factor');
	echo "<br/>\n";
	echo "</td></tr>\n";

	// Amplitude correction
	echo "<tr><td colspan='2'>\n";
	echo "<h3>Apply amplitude correction</h3>\n";
	echo "</td></tr>\n";
	echo "<tr><td>&nbsp;</td><td>\n";
	echo "<input type='radio' name='ampcor' value='0'> None\n";
	echo "</td></tr>\n";

	foreach ($amplist as $amp) {
		$ampfile = Path::join($appionlibdir, 'data', $amp['name'] );
		echo "<TR><td>\n";
		if (file_exists($ampfile)) {
			echo "<A HREF='ampcorplot.php?file=$ampfile&width=800&height=600'>";
			//echo $ampfile;
			echo "<img src='ampcorplot.php?file=$ampfile&width=150&height=75&nomargin=True'>\n";
		}	else {
			echo "&nbsp;";
		}
		echo "</TD><td>\n";
		echo "<B>Resolution limit:</B> $amp[maxfilt]<br/>\n";
		echo "<B>Source:</B> $amp[src]<br/>\n";
		echo "<INPUT TYPE='radio' name='ampcor' value='$amp[name]|~~|$amp[maxfilt]'> Use this amplitude curve\n";
		echo "</TD></tr>\n";
	}
	echo "</table>\n";
	echo "<br/>\n";

	echo "<h4>UCSF Chimera Snapshot Options:</h4>\n";
	echo "<input type'text' name='res' value='$res' size='4'> Resolution\n";
	echo "<br/>\n";
	echo "<input type'text' name='contour' value='$contour' size='4'> Contour Level\n";
	echo "<br/>\n";
	echo "<input type'text' name='mass' value='$mass' size='4'> Mass (in kDa)\n";
	echo "<br/>\n";
	echo "<input type='text' name='zoom' value='$zoom' size='4'> Zoom\n";
	echo "<hr />\n";
	echo "<P>\n";


	echo "<table class='tableborder' border='1' cellpadding='5'>\n";
	echo "<tr><td>\n";
	echo "Low-pass filter: \n";
	echo "</td><td>\n";
	echo "<input type='text' name='lp' size='3' value='$lpval'> &Aring;ngstroms<br/>\n";

	echo "</tr></td><tr><td>\n";
	echo "Median filter: \n";
	echo "</td><td>\n";
	echo "<input type='text' name='median' size='3' value='$median'> Pixels<br/>\n";

	echo "</tr></td><tr><td>\n";
	echo "Radius of outer mask: \n";
	echo "</td><td>\n";
	echo "<input type='text' name='mask' size='4' value='$maskval'> &Aring;ngstroms<br/>\n";

	echo "</tr></td><tr><td>\n";
	echo "Radius of inner mask: \n";
	echo "</td><td>\n";
	echo "<input type='text' name='imask' size='4' value='$imaskval'> &Aring;ngstroms<br/>\n";

	echo "</tr></td><tr><td colspan='2'>\n";
	echo "<input type='checkbox' name='yflip' $yflipcheck>Flip handedness of density<br/>\n";
	echo "</tr></td><tr><td colspan='2'>\n";
	echo "<input type='checkbox' name='invert' $invertcheck>Invert the magnitude of the density<br/>\n";
	if ($symname == 'icos') {
		echo "</tr></td><tr><td colspan='2'>\n";
		echo "<input type='checkbox' name='viper' $vipercheck>Rotate density from EMAN to Viper orientation<br/>\n";
	}
	echo "<input type='hidden' name='symname' value='$symname'>\n";
	echo "</tr></td><tr><td colspan='2'>\n";
	echo "<input type='checkbox' name='norm' $normcheck>Normalize the resulting density<br/>\n";
	echo "</td></tr>\n";
	echo "</table>\n";
	echo "<P>\n";



	echo "<P>\n";
	echo "<INPUT TYPE='hidden' name='apix' value='$apix'>\n";
	echo "<INPUT TYPE='hidden' name='file' value='".($info['volumeDensity'] ?? '')."'>\n";
	echo "<INPUT TYPE='hidden' name='path' value='".($info['path'] ?? '')."'>\n";
	#echo "<INPUT TYPE='hidden' name='outdir' value=$info[path]/postproc>\n";
	echo "<center>\n";
	echo getSubmitForm("Post Process");
	echo "</center>\n";
	echo "</form>\n";

	echo spiderRef();
	echo referenceBox("Sharpening high resolution information in single particle electron cryomicroscopy", 2008, "J.J. Fernandez, D. Luque, J.R. Caston, J.L. Carrascosa", "J Struct Biol.", 164, 1, 18614378, false, false, false);

	echo "<table class='tablebubble'><tr><td>\n";
	echo stacksummarytable($stackid, true);
	echo "</td></tr><tr><td>\n";
	echo modelsummarytable($modelid, true);
	echo "</td></tr></table>\n";

	processing_footer();
	exit();
}

function runPostProc() {
		$headinfo = '';
	/* *******************
	PART 1: Get variables
	******************** */
	$refIterId = ($_GET['refineIter'] ?? null);
	$ampcor=($_POST['ampcor'] ?? null);
	$lp=($_POST['lp'] ?? null);
	$yflip=($_POST['yflip'] ?? null);
	$invert=($_POST['invert'] ?? null);
	$viper=($_POST['viper'] ?? null);
	$bfactor=($_POST['bfactor'] ?? null);
	$file=($_POST['file'] ?? null);
	$path=($_POST['path'] ?? null);
	$apix=($_POST['apix'] ?? null);
	$norm=($_POST['norm'] ?? null);
	$mask=($_POST['mask'] ?? null);
	$imask=($_POST['imask'] ?? null);
	$symname=($_POST['symname'] ?? null);
	$res = ($_POST['res'] ?? null);
	$zoom = ($_POST['zoom'] ?? null);
	$mass = ($_POST['mass'] ?? null);
	$median = ($_POST['median'] ?? null);
	$contour = ($_POST['contour'] ?? null);
	$outdir=($_POST['outdir'] ?? null);
	$densityname = ($_POST['densityname'] ?? null);
	$lrdw = ($_POST['lrdw'] ?? null);
	$resol = ($_POST['resol'] ?? null);
	$ampx = ($_POST['ampx'] ?? null);

	// get session name from expId
	$expId = ($_GET['expId'] ?? null);
	$leginondata = new leginondata();
	$sessioninfo = $leginondata->getSessionInfo($expId);
	$sessname = $sessioninfo['Name'];

	/* *******************
	PART 2: Check for conflicts, if there is an error display the form again
	******************** */
	if ($ampcor && $bfactor)
		createform('<B>ERROR:</B> Select only one of amplitude or b-factor correction');
	if ($ampcor && $lrdw)
		createform('<B>ERROR:</B> Select only one of amplitude correction or LRDW');
	if ($lrdw && $bfactor)
		createform('<B>ERROR:</B> Select only one of LRDW or b-factor correction');
	if (!$ampcor && !$bfactor && !$lrdw)
		createform('<B>ERROR:</B> Select an amplitude adjustment curve or b-factor correction');
	if ($ampcor)
		list($ampfile, $maxfilt) = explode('|~~|',$ampcor);

	/* *******************
	PART 3: Create program command
	******************** */
	$command = "hippostProc.py ";
	$command.= "--reconiterid=$refIterId ";
	$command.= "-s $sessname ";
	$command.= "-f $file ";
	if ($ampcor) {
		$command.= "--amp=$ampfile ";
		if ($maxfilt < $apix*2)
			$maxfilt = $apix*2.1;
		$command.= "--maxfilt=$maxfilt ";
	} elseif ($lrdw) {
		$command.="--lrdw ";
		$command.="--resol=$resol ";
		$command.="--ampx=$ampx ";
	} else {
		$command.="--bfactor ";
	}
	$command.= "--apix=$apix ";
	$command.= "--res=$res ";
	$command.= "--sym=$symname ";
	if ($median) $command.= "--median=$median ";
	if ($zoom) $command.= "--zoom=$zoom ";
	if ($contour) $command.= "--contour=$contour ";
	if ($mass) $command.="--mass=$mass ";
	if ($mask) $command.="--mask=$mask ";
	if ($imask) $command.="--imask=$imask ";
	if ($lp) $command.="--lp=$lp ";
	if ($norm=='on') $command.="--norm ";
	if ($yflip=='on') $command.="--yflip ";
	if ($invert=='on') $command.="--invert ";
	if ($viper=='on') $command.="--viper ";

	/* *******************
	PART 4: Create header info, i.e., references
	******************** */
	// Add reference to top of the page
	$headinfo .= initModelRef(); // main init model ref

	/* *******************
	PART 5: Show or Run Command
	******************** */
	// submit command
	$errors = showOrSubmitCommand($command, $headinfo, 'postproc', $nproc);
	// if error display them
	if ($errors)
		createform($errors);
	exit;
}


?>
