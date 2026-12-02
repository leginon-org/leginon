<?php

require_once "inc/particledata.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/viewer.inc";
require_once "inc/processing.inc";

//This file dumps the best CTF parameters for all images in the session

$expId = ($_GET['expId'] ?? null);
$runId = ($_GET['runId'] ?? null);
$relion = (int)($_GET['relion'] ?? 0);
$preset = ($_GET['preset'] ?? null);
// both go into the shell command below: integers only (prevents command injection)
$ncluster = (int)($_POST['ncluster'] ?? 0); //n_kmeans
$rversion = (int)($_POST['rversion'] ?? 0); //Relion version
checkExptAccessPrivilege($expId,'data');
$appiondb = new particledata();
$leginon = new leginondata();

$ctfrundatas = $appiondb->getCtfRunIds($expId, True);
if (!$ctfrundatas) {
	echo "No CTF information available<br/>\n";
	exit;
}

if(empty($runId))
	$ctfdatas = $appiondb->getBestCtfInfoByResolution($expId);
else
	$ctfdatas = $appiondb->getCtfInfo($runId);

if ($relion >= 1) {
	$data[] = "\ndata_\n\nloop_\n";
	$data[] = "_rlnMicrographName #1\n";
	$data[] = "_rlnCtfImage #2\n";
	$data[] = "_rlnDefocusU #3\n";
	$data[] = "_rlnDefocusV #4\n";
	$data[] = "_rlnDefocusAngle #5\n";
	$data[] = "_rlnVoltage #6\n";
	$data[] = "_rlnSphericalAberration #7\n";
	$data[] = "_rlnAmplitudeContrast #8\n";
	$data[] = "_rlnMagnification #9\n";
	$data[] = "_rlnDetectorPixelSize #10\n";
	$data[] = "_rlnCtfFigureOfMerit #11\n";

	if ($relion >= 2)
		$data[] = "_rlnPhaseShift #12\n";
		$data[] = "_rlnCtfMaxResolution #13\n";
	if ($relion >= 3) {
		$data[] = "_rlnBeamTiltX #14\n";
		$data[] = "_rlnBeamTiltY #15\n";
	}
	# get image info for last image,
	# assume same for all the rest
	$imgid = $ctfdatas[count($ctfdatas)-1]['imageid'];
	$imginfo = $leginon->getImageInfo($imgid);
	//getImageInfo pixelsize is pre-camera-binning
	$pixelsize = $imginfo['pixelsize']*1e10;
	$pixelsize *= $imginfo['binning'];
	$kev = $imginfo['high tension']/1000;
	$cs = $leginon->getCsValueFromSession($expId);
	$m = $leginon->getImageMatrixCalibration($imgid, $type='image-shift coma', $mag_depend=false);
	# if no matrix is defined, leave it as unit vector so raw image shift will be output
	if (empty($m) || (($m['a11'] ?? 0) ==0 and ($m['a12'] ?? 0) ==0 and ($m['a21'] ?? 0) ==0 and ($m['a22'] ?? 0) ==0)) {
		// identity (missing entries were treated as 0 before)
		$m = array('a11'=>1, 'a12'=>0, 'a21'=>0, 'a22'=>1);
	}
}
else $data[] = "image #\tnominal_def\tdefocus_1\tdefocus_2\tangle_astig\tamp_cont\textra_phase_shift\tres(0.8)\tres(0.5)\tres(pkg)\tconf(30/10)\tconf(5_peak)\tconf\tconf(appion)\timage_name\n";
//echo "</br>\n";

foreach ($ctfdatas as $ctfdata) {
	$imgid = $ctfdata['imageid'];
	$filename = $appiondb->getImageNameFromId($imgid);
	if (!empty($preset)) {
		$p = $leginon->getPresetFromImageId($imgid);
		if ($preset != ($p['name'] ?? null) ) continue;
	}
	if ($relion >= 1) {
		$data_string=sprintf("micrographs/%s.mrc micrographs/%s.ctf:mrc %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f",
			$filename,
			$filename,
			$ctfdata['defocus1']*1e10,
			$ctfdata['defocus2']*1e10,
			$ctfdata['angle_astigmatism'],
			$kev,
			$cs,
			$ctfdata['amplitude_contrast'] + $ctfdata['extra_phase_shift'] * (int) ((bool) $relion),
			10000,
			$pixelsize,
			$ctfdata['confidence']
			);
		if ( $relion >= 2 ) {
			$data_string .= sprintf(" %6f", $ctfdata['extra_phase_shift'] * 180.0/3.14159); #degrees
			$ctf50 = ($ctfdata['resolution_50_percent'] >0 )? $ctfdata['resolution_50_percent'] : 100 ; #make it 100A res in case of failure
                        $ctfpack = ($ctfdata['ctffind4_resolution'] > 0)? $ctfdata['ctffind4_resolution'] : 101 ; #make it 101A res in case of failure
                        $ctfbest = ($ctf50 < $ctfpack)? $ctf50 : $ctfpack;   # take the best of the two values
                        $data_string .= sprintf(" %6f", $ctfbest); # add back
		}
		if ( $relion >= 3 ) {
			$beamtiltdata = $leginon->calcImageBeamTilt($ctfdata['is_x'],$ctfdata['is_y'],$m);
			#$beamtiltdata = $leginon->getImageBeamTilt($imgid);
			$data_string .= sprintf(" %.6f", $beamtiltdata['1'] * 1000); #mrad
			$data_string .= sprintf(" %.6f", $beamtiltdata['2'] * 1000); #mrad
		}
		$data[] = $data_string."\n";
	}
	else {
		// regular appion download
		$angtxt = str_pad(sprintf("%.3f",$ctfdata['angle_astigmatism']), 9, " ", STR_PAD_LEFT);
		$data[] = sprintf("%d\t%.4e\t%.5e\t%.5e\t%s\t%.4f\t%.4f\t%.2f\t%.2f\t%.2f\t%.3f\t%.3f\t%.3f\t%.3f\t%s\n",
			$ctfdata['imageid'],
			$ctfdata['defocus'],
			$ctfdata['defocus1'],
			$ctfdata['defocus2'],
			$angtxt,
			$ctfdata['amplitude_contrast'],
			$ctfdata['extra_phase_shift'],
			$ctfdata['resolution_80_percent'],
			$ctfdata['resolution_50_percent'],
			$ctfdata['ctffind4_resolution'],
			$ctfdata['confidence_30_10'],
			$ctfdata['confidence_5_peak'],
			$ctfdata['confidence'],
			$ctfdata['confidence_appion'],
			$filename);
	}
}

$size = 0;
foreach ($data as $line) {
	$size += strlen($line);
}
//echo "filesize $size\n";

//header("Content-Type: application/text");
//header("Content-Type: application/force-download");
//header("Content-Type: application/download");
//header("Content-Transfer-Encoding: binary");
//header("Content-Length: $size");
$expt_runname = sprintf("%05d", $expId);
$expt_runname .= (empty($runId) ) ? '' : sprintf("-run%04d", $runId);
if ($relion >= 1) $downname = sprintf("micrographs_ctf-%s.star",$expt_runname);
else $downname = sprintf("ctfdata-session%s.dat", $expt_runname);
if ($rversion == '3.1') $rversion = 'relion31';
else $rversion = 'relion3';
header("Content-Disposition: attachment; filename=$downname;");

#$dir = sys_get_temp_dir();
#$dir = TEMP_DIR;
$dir = defined("TEMP_DIR") ? TEMP_DIR:"/tmp/";
$tmp = tempnam($dir, $downname);
$handle = fopen($tmp, "w");
foreach ($data as $line) {
    fwrite($handle, $line);
}
fclose($handle);

// error_log("file: " . $tmp);
// error_log("-n_kmeans: " . $ncluster);
// error_log("-r_version: " . $rversion);

// $file = file_get_contents($tmp);
// echo $file;
// exit(0);

$output = exec('cd '.$dir.'; /usr/local/bin/tiltgroup_wrangler_cli.py '.$tmp.' -n_kmeans='.$ncluster.' -r_version='.$rversion );
$outfile = $dir.'/tw_out.star';
if (!is_file($outfile)) {
	// tiltgroup_wrangler_cli.py is missing or produced no output
	echo "Grouped CTF data unavailable: /usr/local/bin/tiltgroup_wrangler_cli.py produced no tw_out.star\n";
	exit;
}
$file = file_get_contents($outfile);
echo $file;
?>
