<?php
/**
 *      The Leginon software is Copyright under 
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

// IF VALUES SUBMITTED, EVALUATE DATA
if (($_POST['process'] ?? null)) {
	runUploadModel();
}

// Create the form page
else {
	createUploadModelForm();
}

function createUploadModelForm($extra=false, $title='UploadModel.py Launcher', $heading='Upload an Initial Model') {
	$particle = new particledata();
	// check if coming directly from a session
	$expId=($_GET['expId'] ?? null);
	$rescale=($_GET['rescale'] ?? null);
	if (($_GET['densityId'] ?? null)) {
		$densityid = ($_GET['densityId'] ?? null);
		$densityinfo = $particle->get3dDensityInfo($densityid);
		$apix = $densityinfo['pixelsize'];
		$res = $densityinfo['resolution'];
		$boxsize = $densityinfo['boxsize'];
		$description = $densityinfo['description'];
	} else {
	// find out if rescaling an existing initial model
		if ($rescale) {
			$modelid=($_GET['modelid'] ?? null);
			$modelinfo = $particle->getInitModelInfo($modelid);
			$_POST['apix'] = $modelinfo['pixelsize'];
			$_POST['res'] = $modelinfo['resolution'];
			$_POST['sym'] = $modelinfo['REF|ApSymmetryData|symmetry'];
		} else {
			if (($_GET['apix'] ?? null))
				$_POST['apix'] = ($_GET['apix'] ?? null);
			if (($_GET['sym'] ?? null))
				$_POST['sym'] = ($_GET['sym'] ?? null);
		}
	}
	

	$projectId=getProjectId();
	$formAction=$_SERVER['PHP_SELF']."?expId=$expId";
	if ($rescale) $formAction .="&rescale=TRUE&modelid=$modelid";
	if ($densityid) $formAction .="&densityId=$densityid";
  
	processing_header($title,$heading,False,True);
	// write out errors, if any came up:
	if ($extra) {
		echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";
	}
  
	echo"<FORM NAME='viewerform' method='POST' ACTION='$formAction'>\n";
	$sessiondata=getSessionList($projectId,$expId);
	$sessioninfo=$sessiondata['info'];
	
	if (!empty($sessioninfo)) {
		$outdir=getBaseAppionPath($sessioninfo).'/models';
		$outdir=$outdir."/accepted";
		$sessionname=$sessioninfo['Name'];
		echo "<input type='hidden' name='sessionname' value='$sessionname'>\n";
	}
  
	// Set any existing parameters in form
	$apix = (($_POST['apix'] ?? null)) ? ($_POST['apix'] ?? null) : $apix;
	$res = (($_POST['res'] ?? null)) ? ($_POST['res'] ?? null) : $res;
	$boxsize = (($_POST['boxsize'] ?? null)) ? ($_POST['boxsize'] ?? null) : $boxsize;
	$contour = (($_POST['contour'] ?? null)) ? ($_POST['contour'] ?? null) : '1.5';
	$mass = (($_POST['mass'] ?? null)) ? ($_POST['mass'] ?? null) : '';
	$zoom = (($_POST['zoom'] ?? null)) ? ($_POST['zoom'] ?? null) : '1.0';
	$model = (($_POST['model'] ?? null)) ? ($_POST['model'] ?? null) : '';
	$modelname = (($_POST['modelname'] ?? null)) ? ($_POST['modelname'] ?? null) : '';
	$description = (($_POST['description'] ?? null)) ? ($_POST['description'] ?? null): $description;
	$outdir = (($_POST['outdir'] ?? null)) ? ($_POST['outdir'] ?? null): $outdir;
	$newmodel = (($_POST['newmodel'] ?? null)) ? ($_POST['newmodel'] ?? null) : $outdir.'/rescale.mrc';
  
	$syms = $particle->getSymmetries();
	echo"
  <TABLE BORDER=3 CLASS=tableborder>
  <TR>
    <TD VALIGN='TOP'>\n";
	echo"<table>
    <TR>
      <TD VALIGN='TOP'>";
	if ($rescale) echo "
      <br>\n
      <B>New Model Name:</B><br>
      <INPUT TYPE='text' NAME='newmodel' VALUE='$newmodel' SIZE='50'><br />\n";
	else {
		if ($densityid) {
			echo "<b> 3D density id: $densityid<b><br/>\n";
		} else {
			echo"<b>Model file name with path </b><i>(mrc-file-format)</i>:<br />\n";
			echo "<INPUT TYPE='text' NAME='modelname' VALUE='$modelname' SIZE='50'><br />\n";
		}
	}
	echo"
      <P>
      <B>Model Description:</B><br>
      <TEXTAREA NAME='description' ROWS='3' COLS='65'>$description</TEXTAREA><br><br>
		<B>Output Directory:</B><br>
		<input type='text' name='outdir' value='$outdir' size='50'>
      </TD>
    </tr>
    <TR>
      <TD VALIGN='TOP' CLASS='tablebg'>
      <P>
      <B>Model Symmetry:</B>\n";
	if ($rescale) {
		$symid=$modelinfo['REF|ApSymmetryData|symmetry'];
		$symmetry=$particle->getSymInfo($symid);
		$res = $modelinfo['resolution'];
		$apix = (($_POST['apix'] ?? null)) ? ($_POST['apix'] ?? null) : $modelinfo['pixelsize'];
		$boxsize = (($_POST['boxsize'] ?? null)) ? ($_POST['boxsize'] ?? null) : $modelinfo['boxsize'];
		echo "$symmetry[symmetry]<br>
    <INPUT TYPE='hidden' NAME='sym' VALUE='$symid'>
    <B>Model Resolution:</B> $res<br>
    <INPUT TYPE='hidden' NAME='res' VALUE='$res' SIZE='5'>
    <INPUT TYPE='text' NAME='apix' SIZE='5' VALUE='$apix'><B>New Pixel Size</B> (originally $modelinfo[pixelsize])<br>
    <INPUT TYPE='hidden' NAME='origapix' VALUE='$modelinfo[pixelsize]'>
    <INPUT TYPE='text' NAME='boxsize' SIZE='5' VALUE='$boxsize'><B>New Box Size</B> (originally $modelinfo[boxsize])<br>\n";
	}
	else {
	   echo "<select name='sym'>\n";
	   echo "<option value=''>select one...</option>\n";
		foreach ($syms as $sym) {
			echo "<option value='$sym[DEF_id]'";
			if ($sym['DEF_id']==($_POST['sym'] ?? null)) echo " SELECTED";
			echo ">$sym[symmetry]";
			if ($sym['symmetry']=='C1') echo " (no symmetry)";
			echo "</option>\n";
		}
		echo "</select>\n";
		echo "<P>\n";
		echo "<INPUT TYPE='text' NAME='res' VALUE='$res' SIZE='5'> Model Resolution\n";
 		echo "<br />\n";
 		echo "<INPUT TYPE='text' NAME='apix' SIZE='5' VALUE='$apix'>\n";
 		echo "Pixel Size <FONT SIZE='-2'>(in &Aring;ngstroms per pixel)</FONT>\n";
		if ($densityid) {
			echo "<br />\n";
			echo "<INPUT TYPE='text' NAME='boxsize' SIZE='5' VALUE='$boxsize'>\n";
			echo "Square Box Size <FONT SIZE='-2'>(in pixels)</FONT>\n";
		}
	}

	echo "</td></tr>\n";
	echo "<tr><td valign='top' class='tablebg'>\n";

	echo "<input type='checkbox' name='viper2eman' $viper2eman>\n";
	echo docpop('viper2eman', "convert VIPER to EMAN orientation");

	echo "
      <P>
      <B>Snapshot Options:</B>
      <br>
      <INPUT TYPE='text' NAME='contour' VALUE='$contour' SIZE='5'> Contour Level
      <br>
      <INPUT TYPE='text' NAME='mass' VALUE='$mass' SIZE='5'> Mass (in kDa)
      <br>
      <INPUT TYPE='text' NAME='zoom' VALUE='$zoom' SIZE='5'> Zoom
      <P>
      </TD>
    </tr>
    </table>
  </TD>
  </tr>
  <TR>
    <TD ALIGN='CENTER'>
      <hr>
	";
	echo getSubmitForm("Upload Model");
	echo "
        </td>
	</tr>
  </table>
  </form>\n";

	echo initModelRef();

	processing_footer();
	exit;
}

function runUploadModel() {
	/* *******************
	PART 1: Get variables
	******************** */
	$modelid = ($_GET['modelid'] ?? null);
	$densityid = ($_GET['densityId'] ?? null);
	$boxsize=($_POST['boxsize'] ?? null);
	$contour=($_POST['contour'] ?? null);
	$mass=($_POST['mass'] ?? null);
	$zoom=($_POST['zoom'] ?? null);
	$session=($_POST['sessionname'] ?? null);
	$apix=($_POST['apix'] ?? null);
	$model=($_POST['model'] ?? null);
	if (($_POST['modelname'] ?? null))
		$model=($_POST['modelname'] ?? null);
	$description=($_POST['description'] ?? null);
	$res=($_POST['res'] ?? null);
	$sym = ($_POST['sym'] ?? null);
	$runname = getTimestring();

	/* *******************
	PART 2: Check for conflicts, if there is an error display the form again
	******************** */
	//make sure a model root was entered if upload an independent file
	if (!$modelid && !$densityid && !$model)
		createUploadModelForm("<B>ERROR:</B> Enter a root name of the model");

	// if rescaling, make sure there is a boxsize
	if (($_POST['newmodel'] ?? null)) {
		$model=($_POST['newmodel'] ?? null);
		$origapix=($_POST['origapix'] ?? null);
		if (!$boxsize)
			createUploadModelForm("<B>ERROR:</B> Enter the final box size of the model");
	}

	//make sure a apix was provided
	if (!$apix)
		createUploadModelForm("<B>ERROR:</B> Enter the pixel size");

	//make sure a description was provided
	if (!$description)
		createUploadModelForm("<B>ERROR:</B> Enter a brief description of the model");

	//make sure a resolution was provided
	if (!$res)
		createUploadModelForm("<B>ERROR:</B> Enter the model resolution");

	// make sure a symmetry was selected
	if (!$sym)
		createUploadModelForm("<B>ERROR:</B> Select a symmetry");

	/* *******************
	PART 3: Create program command
	******************** */

	$command = "uploadModel.py ";

	// set runname according to upload type
	if ($densityid) {
		$command.="--densityid=$densityid ";
		$runname = density.$densityid."_".$runname;
	} else {
		if ($modelid) {
			$command.="--modelid=$modelid ";
			$runname = density.$modelid."_".$runname;
		} else {
			$command.="--file=$model ";	
			$basename = basename($model);
			$prefixnames = explode("-",$basename);
			if (count($prefixnames) > 1) {
				$runname = $prefixnames[0]."_".$runname;
			} else {
				$runname = "file"."_".$runname;
			}
		}
	}
	$_POST['runname'] = $runname;
	$command.="--runname=$runname ";
	$command.="--session=$session ";
	$command.="--apix=$apix ";
	$command.="--res=$res ";
	$command.="--symmetry=$sym ";
	if ($boxsize)
		$command.="--boxsize=$boxsize ";
	if ($contour)
		$command.="--contour=$contour ";
	if ($mass)
		$command.="--mass=$mass ";
	if ($zoom)
		$command.="--zoom=$zoom ";
	$command.="--description=\"$description\" ";
	if (($_POST['viper2eman'] ?? null)=='on')
		$command.="--viper2eman " ;

	/* *******************
	PART 4: Create header info, i.e., references
	******************** */

	// Add reference to top of the page
	$headinfo .= initModelRef(); // main initModelRef ref

	/* *******************
	PART 5: Show or Run Command
	******************** */

	// submit command
	$errors = showOrSubmitCommand($command, $headinfo, 'uploadmodel', $nproc);

	// if error display them
	if ($errors)
		createUploadModelForm($errors);
	exit;
}
?>
