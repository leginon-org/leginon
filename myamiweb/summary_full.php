<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require_once "inc/leginon.inc";
require_once "inc/project.inc";

login_header(PROJECT_TITLE);

if (defined('PROCESSING')) {
	$ptcl = (@require_once "inc/particledata.inc") ? true : false;
}


// --- Set  experimentId
$lastId = $leginondata->getLastSessionId();
$expId = (empty($_GET['expId'])) ? $lastId : ($_GET['expId'] ?? null);
// used by the defocus section below; before, only set inside the image-stats loop
$sessionId = $expId;
$sessioninfo = $leginondata->getSessionInfo($expId);
$title = $sessioninfo['Name'];

//Block unauthorized user
checkExptAccessPrivilege($expId,'data');

$projectdata = new project();
$projectdb = $projectdata->checkDBConnection();
if($projectdb) {
	$currentproject = $projectdata->getProjectFromSession($sessioninfo['Name']);
	$proj_link= '<a class="header" target="project" href="'.PROJECT_URL."getproject.php?projectId=".$currentproject['projectId'].'">'.$currentproject['name'].'</a>';
}


?>
<STYLE type="text/css">
DIV.comment_section { text-align: justify; 
		margin-top: 5px;
		font-size: 10pt}
DIV.comment_subsection { text-indent: 2em;
		font-size: 10pt;
		margin-top: 5px ;
		margin-bottom: 15px ;
	}
</STYLE>
<script>
function init() {
	this.focus();
}

</script>
</head>

<body onload="init();" >
<table border=0 cellpadding=10>
<tr>
 <td>
  <a class="header" HREF="index.php">&lt;index&gt;</a>
 </td>
 <td>
  <a class="header" HREF="3wviewer.php?expId=<?php echo $expId; ?>">&lt;view <?php echo $title; ?>&gt;</a>
 </td>
</tr>
</table>
<table border="0" cellpadding=10>
<tr valign="top">
	<td colspan="2">
	<?php echo divtitle("Summary of $title Experiment"); ?>
	</td>
</tr>
	<?php $proj_html=($currentproject) ? '<tr><td><span class="datafield0">Project: </span>'.$proj_link.'</td></tr>'."\n" :''; echo $proj_html; ?>
<tr valign="top">
	<td>
<?php
$sessioninfo = $leginondata->getSessionInfo($expId);
if (!empty($sessioninfo)) {
	echo divtitle("Experiment Information");
	echo "<table border='0'>\n";
	$i=0;
	foreach($sessioninfo as $k=>$v) {
		if (preg_match('%Purpose%i', $k))
			continue;
		if (preg_match('%timestamp%i', $k))
			continue;
		echo formatHtmlRow($k, $v);
	}
	echo "</table>\n";
}

function editSessionPurposeTable($expId, $purposev) {
	// Edit and update Session description
	global $leginondata;
	if ( !empty($_POST['purpose']) && $purposev != ($_POST['purpose'] ?? null) ) {
		$leginondata->updateSessionPurpose($expId, ($_POST['purpose'] ?? null));
		$purposev = ($_POST['purpose'] ?? null);
	}
	$display = '
		<table border="0" cellpadding="0" >
			<tr><td>
			<form name="purposeform" method="POST" action="'.($_SERVER['REQUEST_URI'] ?? '').'">
				<table border="0" cellpadding="0" >
					<tr valign="bottom" width=50>
						<td>
						<td rowspan="1" ><b>Purpose:</b><br>
							<textarea class="textarea" name="purpose" rows="1" cols="40" wrap="virtual"
									>'.$purposev.'</textarea>
						</td><td>
							<input class="bt1" type="button" name="save purpose" value="Save" onclick=\'javascript:document.purposeform.submit()\'/>
						</td>
					</tr>
				</table>
			</form>
			</td></tr>
		</table>
		';
	return $display;
}

function staticSessionPurposeTable($expId, $purposev) {
	$display .= ' '
			.'<table border="0"> '
			.formatHtmlRow('Purpose', $purposev)
		.'</table>';
	return $display;
}
	
if (hasExptAdminPrivilege($expId,$privilege_type='data')) {
	echo editSessionPurposeTable($expId, $sessioninfo['Purpose']);
} else {
	echo staticSessionPurposeTable('Purpose',$sessioninfo['Purpose']);
}

echo "</td>";
$summary = $leginondata->getSummary($expId);
$timingstats2 = $leginondata->getPresetTiming($expId);
$timingstats = $leginondata->getTimingStats($expId);
//print_r($timingstats);
$tot_time=0;
foreach ((array)$timingstats as $t) {
	$images_time[$t['name']]=$t['time'];
	$images_mean[$t['name']]=$t['mean'];
	$images_stdev[$t['name']]=$t['stdev'];
	$images_min[$t['name']]=$t['min'];
	$images_max[$t['name']]=$t['max'];
	$tot_time += $t['time_in_sec'];
}
$presets = $leginondata->getDataTypes($expId);

if (!empty($summary)) {
	$summary_fields[]="Preset<BR>label";
	$summary_fields[]="mag";
	$summary_fields[]="#images";
	if (!empty($images_time)) {
		//$summary_fields[]="time";
		//$summary_fields[]="min";
		//$summary_fields[]="max";
		$summary_fields[]="readout<br />mean";
		$summary_fields[]="readout<br />stdev";
		$summary_fields[]="between<br />mean";
		$summary_fields[]="between<br />stdev";
	}
	$table_head = '';
	foreach($summary_fields as $s_f) {
		$table_head.="<th>$s_f</th>";
	}
	echo "<td>";
	echo divtitle("Images Acquired");
	echo "<table class='tableborder' border='1' cellspacing='1' cellpadding='5'>\n";
	echo "<tr >". $table_head."</tr>";
	$tot_imgs = 0;
	foreach($summary as $s) {
		echo formatArrayHtmlRow(
				$s['name'],
				$s['magnification'],
				$s['nb'],
				//$images_time[$s['name']],
				//$images_min[$s['name']],
				//$images_max[$s['name']],
				$images_mean[$s['name']] ?? null,
				$images_stdev[$s['name']] ?? null,
				$timingstats2[$s['name']]['mean'] ?? null,
				$timingstats2[$s['name']]['stdev'] ?? null
		);
		$tot_imgs += $s['nb'];
	}
	echo "</table>\n";
	echo "<p><b>Total images:</b> $tot_imgs ";

	$totalsecs = $leginondata->getSessionDuration($expId);
	$totaltime = $leginondata->formatDuration($totalsecs);

	echo " <b>Duration:</b> $totaltime";
	echo divtitle("Timing");
	echo "<a href='timing.php?Id=$expId'>Timing report &raquo;</a>";
	echo "</td>";
	
}
echo "</td>";
echo "</tr>";
echo "<tr>";
echo "<td valign='top' colspan='1'>";
echo divtitle("Drift ");
echo "<a href='driftreport.php?Id=$expId&maxr=50'>report &raquo;</a>";
echo "<table border='0'>\n";
	echo "<tr>";
		echo "<td>";
		$graph_prefix = '';
		if (in_array("esn",$presets)) {
			$graph_prefix = 'dddriftstatsgraph.php?expId='.$expId.'&preset=esn&w=512';
		}
		elseif (in_array("enn",$presets)) {
			$graph_prefix = 'dddriftstatsgraph.php?expId='.$expId.'&preset=enn&w=512';
		}

		echo "<a href='".$graph_prefix."'>";
		echo "<img border='0' src='".$graph_prefix."'>";
	#echo "<a href='avgdriftgraph.php?vd=1&Id=$expId'>[data]</a>";
	#echo "<a href='avgdriftgraph.php?vs=1&Id=$expId'>[sql]</a><br>";
	#echo "<a href='avgdriftgraph.php?Id=$expId&maxr=50'>";
	#echo "<img border='0' src='avgdriftgraph.php?w=256&Id=$expId&maxr=50'>";
	echo "</a>";
		echo "</td>";
	echo "</tr>";
echo "</table>\n";
echo "</td>";
#echo "<td valign='top' >";
#echo divtitle("Temperature");
#$channels = "&ch0=1&ch1=1&ch2=1&ch4=1&ch5=1&ch6=1&ch7=1&opt=1";
#echo "<a href='temperaturereport.php?Id=$expId$channels'>report &raquo;</a>";
#echo "<table border='0'>\n";
	#echo "<tr>";
		#echo "<td>";
	#echo "<a href='temperaturegraph.php?vd=1&Id=$expId$channels'>[data]</a>";
	#echo "<a href='temperaturegraph.php?vs=1&Id=$expId$channels'>[sql]</a><br>";
	#echo "<a href='temperaturegraph.php?Id=$expId$channels'>";
	#echo "<img border='0' src='temperaturegraph.php?w=256&Id=$expId$channels'>";
	#echo "</a>";
		#echo "</td>";
	#echo "</tr>";
#echo "</table>\n";
#echo "</td>";
echo "</tr>";
	echo "<tr>";
	echo "<td colspan='2'>";
	echo divtitle("Image Stats");
	$r = $leginondata->getImageStats($expId);
if ($r) {
	echo "<a href='imagestatsreport.php?Id=$expId'>report &raquo;</a>";
	echo "<table border='0'>\n";
	$n=0;
	echo "<tr>";
	foreach ($presets as $preset) {
        if (count($presets) > 1 && $preset == 'manual') continue;
		$sessionId=$expId;
		
		if ($n%3==0) {
			echo "</tr>";
			echo "<tr>";
		}
		$n++;
?>
	<td>
	Preset: <?php echo $preset; ?>
	<a href="imagestatsgraph.php?vdata=1&Id=<?php echo $sessionId; ?>&preset=<?php echo $preset; ?>">[data]</a>
	<a href="imagestatsgraph.php?vs=1&Id=<?php echo $sessionId; ?>&preset=<?php echo $preset; ?>">[sql]</a><br>
	<a href="imagestatsgraph.php?Id=<?php echo $sessionId; ?>&preset=<?php echo $preset; ?>"><img border="0"  src="imagestatsgraph.php?w=210&Id=<?php echo $sessionId; ?>&preset=<?php echo $preset; ?>"></a>
	</td>
<?php
	}
echo "</tr>";
echo "</table>";
} else echo "no Image Stats information available";
echo "</td>";
echo "</tr>";
$icethicknesspresets = $leginondata->getIceThicknessPresets($expId);
	echo "<tr>";
	echo "<td colspan='2'>";
	echo divtitle("Ice Thickness estimated from holefinder");
	if (!empty($icethicknesspresets)) {
	echo "<table border='0'>\n";
	echo "<tr>";
		echo "<td>";
		echo "<a href='densityreport.php?Id=$expId'>report &raquo;</a>";
		echo "</td>";
	echo "</tr>";
	echo "<tr>";
	foreach($icethicknesspresets as $preset) {
		echo "<td>";
		echo "Preset: ".$preset['name'];
		echo "<a href='icegraph.php?Id=$expId&vdata=1&preset=".$preset['name']."'>[data]</a>";
		echo "<a href='icegraph.php?Id=$expId&vs=1&preset=".$preset['name']."'>[sql]</a><br>";
		echo "<a href='icegraph.php?Id=$expId&preset=".$preset['name']."'>";
		echo "<img border='0' src='icegraph.php?Id=$expId&w=256&preset=".$preset['name']."'>";
		echo "</a>\n";
		echo "</td>\n";
	}
	echo "</tr>\n";
	echo "</table>\n";
} else echo "no Ice Thickness information available";
	echo "</td>";


$icethicknesszlp = $leginondata->getZeroLossIceThickness($expId); # see if anything was collected
	echo "<tr>";
	echo "<td colspan='2'>";
	echo divtitle("ZLP Ice Thickness");
	if (!empty($icethicknesszlp)) {
		echo "<table border='0'>\n";
		echo "<tr>";
		echo "<td>";
		echo "<a href='zlpdensityreport.php?Id=$expId'>report &raquo;</a>";
		echo "</td>";
	echo "</tr>";
	echo "<tr>";
	echo "<tr>";
		echo "<td>";
		echo "<a href='zlp_icegraph.php?Id=$expId&vdata=1'>[data]</a>";
		echo "<a href='zlp_icegraph.php?Id=$expId&vs=1'>[sql]</a><br>";
		//echo "<a href='zlp_icegraph.php?Id=$expId?h=256'>";
		echo "<a href='zlp_icegraph.php?Id=$expId&w=1024&h=512&truncate=true'>";
		echo "<img border='0' src='zlp_icegraph.php?Id=$expId&w=512&h=256'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "</tr>\n";
		echo "<tr>";
		echo "<td>";
		echo "<a href='zlp_icegraph2.php?Id=$expId&w=1024&h=512&truncate=true'>";
		echo "<img border='0' src='zlp_icegraph2.php?Id=$expId&w=512&h=256'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "</tr>\n";
		echo "</table>\n";

	} else echo "no ZLP Ice Thickness information available";
		echo "</td>";

	
$icethicknessobj = $leginondata->getObjIceThickness($expId); # see if anything was collected
	echo "<tr>";
	echo "<td colspan='2'>";
	echo divtitle("Aperture Limited Scattering Ice Thickness");
	if (!empty($icethicknessobj)) {
		echo "<table border='0'>\n";
		echo "<tr>";
		echo "<td>";
		echo "<a href='objdensityreport.php?Id=$expId'>report &raquo;</a>";
		echo "</td>";
	echo "</tr>";
	echo "<tr>";
	echo "<tr>";
		echo "<td>";
		echo "<a href='obj_icegraph.php?Id=$expId&vdata=1'>[data]</a>";
		echo "<a href='obj_icegraph.php?Id=$expId&vs=1'>[sql]</a><br>";
		//echo "<a href='zlp_icegraph.php?Id=$expId?h=256'>";
		echo "<a href='obj_icegraph.php?Id=$expId&w=1024&h=512&truncate=true'>";
		echo "<img border='0' src='obj_icegraph.php?Id=$expId&w=512&h=256'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "</tr>\n";

		echo "<tr>";
		echo "<td>";
		echo "<a href='obj_icegraph2.php?Id=$expId&w=1024&h=512&truncate=true'>";
		echo "<img border='0' src='obj_icegraph2.php?Id=$expId&w=512&h=256'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "</tr>\n";

		echo "</table>\n";

	} else { 
		echo "no Aperture Limited Scattering Ice Thickness information available";
		echo "<a href='obj_icegraph.php?Id=$expId&vdata=1'>[data]</a>";
		echo "<a href='obj_icegraph.php?Id=$expId&vs=1'>[sql]</a><br>";

		echo "</td>";

		}
?>
</tr>
<?php

	echo "<tr>";
	echo "<td colspan='2'>";
	echo divtitle("Relate Holefinder Ice Thickness to Measured Ice Thickness ");
	if (!empty($icethicknesspresets)) {
	echo "<table border='0'>\n";
	echo "<tr>";
	foreach($icethicknesspresets as $preset) {
		echo "<td>";
		echo "Preset: ".$preset['name'];
		echo "<a href='holeice_to_alsice_graph.php?Id=$expId&vdata=1&preset=".$preset['name']."'>[data]</a>";
		echo "<a href='holeice_to_alsice_graph.php?Id=$expId&vs=1&preset=".$preset['name']."'>[sql]</a><br>";
		echo "<a href='holeice_to_alsice_graph.php?Id=$expId&w=1024&h=512&preset=".$preset['name']."'>";
		echo "<img border='0' src='holeice_to_alsice_graph.php?Id=$expId&w=700&h=500&preset=".$preset['name']."'>";
		echo "</a>\n";
		echo "</td>\n";
	}
	echo "</tr>\n";
	echo "</table>\n";
} else echo "no Holefinder Ice Thickness information available";
	echo "</td>";


$imageshiftpresets = $leginondata->getImageShiftPresets($expId);
echo "<tr>";
echo "<td colspan='2'>";
echo divtitle("Image Shift");
if (!empty($imageshiftpresets)) {
	echo "<table border='0'>\n";
	echo "<tr>";
		echo "<td>";
		echo "<a href='imageshiftreport.php?Id=$expId'>report &raquo;</a>";
		echo "</td>";
	echo "</tr>";
	foreach($imageshiftpresets as $preset) {
		$stats = $leginondata->getImageScopeXYValues($expId,$preset['name'],'image shift',True);
		if (!$stats['x']['stddev']) continue;
		echo "<tr><td colspan='2'>";
		foreach (array_keys($stats) as $key) 
			printf('%s mean= %.2f stddev= %.2f </br>',$key, $stats[$key]['avg']*1e6,$stats[$key]['stddev']*1e6);
		echo "</td></tr>";
		echo "<tr>";
		echo "<td>";
		echo "Preset: ".$preset['name'];
		echo "<a href='imageshiftgraph.php?Id=$expId&vdata=1&preset=".$preset['name']."'>[data]</a>";
		echo "<a href='imageshiftgraph.php?Id=$expId&vs=1&preset=".$preset['name']."'>[sql]</a><br>";
		echo "<a href='imageshiftgraph.php?Id=$expId&preset=".$preset['name']."'>";
		echo "<img border='0' src='imageshiftgraph.php?Id=$expId&w=256&preset=".$preset['name']."'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "<td>";
		echo "<a href='imageshiftgraph.php?Id=$expId&hg=1&haxis=x&vdata=1&preset=".$preset['name']."'>[data]</a>";
		echo "<a href='imageshiftgraph.php?Id=$expId&hg=1&haxis=x&vs=1&preset=".$preset['name']."'>[sql]</a><br>";
		echo "<a href='imageshiftgraph.php?Id=$expId&hg=1&haxis=x&preset=".$preset['name']."'>";
		echo "<img border='0' src='imageshiftgraph.php?Id=$expId&hg=1&haxis=x&w=256&preset=".$preset['name']."'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "<td>";
		echo "<a href='imageshiftgraph.php?Id=$expId&hg=1&vdata=1&preset=".$preset['name']."'>[data]</a>";
		echo "<a href='imageshiftgraph.php?Id=$expId&hg=1&vs=1&preset=".$preset['name']."'>[sql]</a><br>";
		echo "<a href='imageshiftgraph.php?Id=$expId&hg=1&preset=".$preset['name']."'>";
		echo "<img border='0' src='imageshiftgraph.php?Id=$expId&hg=1&w=256&preset=".$preset['name']."'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "</tr>\n";
	}
	echo "</table>\n";
} else echo "no Image Shift information available";

	$imageshiftname = $preset['name'];
	$imageshiftdownlink = "<h3>";
	$imageshiftdownlink .= "<a href='downloadimageshiftdata.php?expId=$expId&preset=$imageshiftname&vdata=1'>\n";
	$imageshiftdownlink .= "  <img style='vertical-align:middle' src='processing/img/download_arrow.png' border='0' width='16' height='17' alt='download EPU-style XML  files for Cryosparc 4.4'>&nbsp;download EPU-style XML files for CryoSparc 4.4\n";
	$imageshiftdownlink .= "</a></h3>\n";
	echo $imageshiftdownlink ;
	echo "</td>";
	
?>
</tr>
<?php
$defocusresults = $leginondata->getFocusResultData($expId, 'both','all','ok');
	echo "<tr>";
	echo "<td colspan='2'>";
	echo divtitle("Autofocus Results");
	if (!empty($defocusresults)) {
		echo "<table border='0'>\n";
		echo "<tr>";
		echo "<td>";
		echo "<a href='autofocusgraph.php?Id=$expId&vd=1'>[data]</a>";
		echo "<a href='autofocusgraph.php?Id=$expId&vs=1'>[sql]</a><br>";
		echo "<a href='autofocusgraph.php?Id=$expId'>";
		echo "<img border='0' src='autofocusgraph.php?Id=$expId&w=256'>";
		echo "</a>\n";
		echo "</td><td>\n";
		echo "<a href='zheightgraph.php?Id=$expId&vd=1'>[data]</a><br>";
		echo "<a href='zheightgraph.php?Id=$expId'>";
		echo "<img border='0' src='zheightgraph.php?Id=$expId&w=256'>";
		echo "</td>\n";
		echo "</tr>\n";
		echo "</table>\n";
} else echo "no Autofocus information available";
	echo "</td>";
	echo "</tr>";
	echo "<tr>";
	echo '<td colspan="2">';
	foreach ($presets as $preset) {
		$presetinfo=$leginondata->getPresetFromSessionId($sessionId, $preset);
		$displaystat=false;
		foreach ((array)$presetinfo as $row) {
			$displaystat=($row['defocus range min'] && $row['defocus range max']) ? true:false;
			if ($displaystat)
			break;
		}
		if (!$displaystat)
				continue;
		$cstats=$leginondata->getDefocus($sessionId, $preset, true);
		$cstats['preset']=$preset;
		$img='<a href="defocusgraph.php?hg=1&vdata=1&Id='.$sessionId
				.'&preset='.$preset.'">[data]</a> '
				.'<a href="defocusgraph.php?hg=1&vs=1&Id='.$sessionId
				.'&preset='.$preset.'">[sql]</a><br />'
				.'<a href="defocusgraph.php?hg=1&Id='.$sessionId
				.'&preset='.$preset.'"><img border="0"  src="defocusgraph.php?hg=1&w=210'
				.'&Id='.$sessionId.'&preset='.$preset.'"></a>';
		$cstats['img']=$img;
		$ds['defocus'][]=$cstats;
	}
	$display_keys = array ( 'preset', 'nb', 'min', 'max', 'avg', 'stddev', 'img');
	if ($ptcl) {
		echo displayCTFstats($ds ?? null, $display_keys);
	}
?>
</td>
</tr>
<?php
$xpresets = $leginondata->getDataTypes($expId);
echo "<tr>";
echo "<td colspan='2'>";
echo divtitle("Laser Phase Plate");
if (!empty($xpresets)) {
	echo "<table border='0'>\n";
	echo "<tr>";
		echo "<td>";
		echo "<a href='lppreport.php?Id=$expId'>report &raquo;</a>";
		echo "</td>";
	echo "</tr>";
	foreach($xpresets as $preset_name) {
		$stats = $leginondata->getImageScopeXYValues($expId,$preset_name,'phase plate plane shift',True);
		if (!$stats['x']['stddev']) continue;
		echo "<tr><td colspan='2'>";
		foreach (array_keys($stats) as $key) 
			printf('%s mean= %.2f stddev= %.2f </br>',$key, $stats[$key]['avg']*1e6,$stats[$key]['stddev']*1e6);
		echo "</td></tr>";
		echo "<tr>";
		echo "<td>";
		echo "Preset: ".$preset_name;
		echo "<a href='xtiltgraph.php?Id=$expId&vdata=1&preset=".$preset_name."'>[data]</a>";
		echo "<a href='xtiltgraph.php?Id=$expId&vs=1&preset=".$preset_name."'>[sql]</a>";
		$allxlink = "<a href='lppdata.php?Id=$expId&preset=".$preset_name."&vdata=1'>\n";
		$allxlink .= "[all lpp-related scope data]</a></h3>\n";
		echo $allxlink ;
		echo "<a href='xtiltgraph.php?Id=$expId&w=512&preset=".$preset_name."'>";
		echo "<br>";
		echo "<img border='0' src='xtiltgraph.php?Id=$expId&w=256&preset=".$preset_name."'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "<td>";
		echo "<a href='xtiltgraph.php?Id=$expId&hg=1&haxis=x&vdata=1&preset=".$preset_name."'>[data]</a>";
		echo "<a href='xtiltgraph.php?Id=$expId&hg=1&haxis=x&vs=1&preset=".$preset_name."'>[sql]</a><br>";
		echo "<a href='xtiltgraph.php?Id=$expId&hg=1&haxis=x&preset=".$preset_name."'>";
		echo "<img border='0' src='xtiltgraph.php?Id=$expId&hg=1&haxis=x&w=256&preset=".$preset_name."'>";
		echo "</a>\n";
		echo "</td>\n";
		echo "</tr>\n";
	}
	echo "</table>\n";
} else echo "no LPP information available";
	echo "</td>";
?>
</tr>
<tr>
<td colspan="2">
<?php
//Comments
$comments = $leginondata->getComments($expId);
if (!empty($comments)) {
	echo divtitle("Comments");
	foreach ($comments as $c) {
		$name = ($c['name']) ? " - ".$c['name']." wrote: " : ":";
		echo '<div class="comment_section">';
		echo "<span style='color: #777777'>".$c['timestamp']."</span>".$name;
		echo '<div class="comment_subsection"><p style="margin: 0px 0px 10px 0px ">';
		echo $c['comment'];
		echo "</div>";
		echo "</div>";
	}
}
?>
</td>
</tr>
<tr>
<td colspan="2">
<?php
$minres = (is_numeric($_POST['mres'] ?? null)) ? ($_POST['mres'] ?? null) 
		: (is_numeric($_GET['mres'] ?? null) ? ($_GET['mres'] ?? null) : false);

if ($ptcl) {
echo divtitle("CTF");
$sessionId=$expId;
$particle = new particledata();
if ($particle->hasCtfData($sessionId)) {

	echo "<a href='processing/ctfreport.php?showmore=0&expId=$sessionId'>fast report &raquo;</a>\n";
	echo "<br>";
	echo "<a href='processing/ctfreport_orig.php?showmore=1&expId=$sessionId'>original full report &raquo;</a>\n";
	?>
	<form method="POST" action="<?php echo $_SERVER['REQUEST_URI']; ?>">
		maximum allowed CTF appion resolution (&Aring;):<input class="field" name="mres" type="text" size="5" value="<?php echo $minres; ?>">
	</form>
	<?php

	$urlmres = ($minres) ? "&mres=$minres" : "";

	$display_keys = array ( 'preset', 'nb', 'min', 'max', 'avg', 'stddev', 'img');
	$fields = array('defocus1', 'resolution_appion', 'confidence','difference_from_nom');
	$bestctf = $particle->getBestStats($fields, $sessionId, $minres);
	
	if ($bestctf) {
		//phase shift progression
		echo '</td></tr><tr><td>'."\n";
		echo 'Phase shift by phase plate';
		$phasegraph = '<a href="processing/phaseshiftgraph.php?expId='.$sessionId.'&hg=0'
							.'&s=1'.$urlmres.'">'
							.'<img border="0" src="processing/phaseshiftgraph.php?w=300&s=1&expId='.$sessionId
							.''.$urlmres.'"></a>';
		echo '</td></tr><tr><td>'."\n";
		echo $phasegraph;
		echo "<a href='processing/phaseshiftgraph.php?vd=1&s=1&hg=0&expId=$expId'>[data]</a>";
		echo '</td></tr><tr><td>'."\n";

		//Summary table
		echo 'Summary';
		foreach($bestctf as $field=>$data) {
			foreach($data as $k=>$v) {
				$preset = $bestctf[$field][$k]['name'];
				if ($field !='difference') {
					$cdf='<a href="processing/ctfgraph.php?expId='.$sessionId.'&hg=1'
							.'&s=1&f='.$field.'&preset='.$preset.''.$urlmres.'">'
							.'<img border="0" src="processing/ctfgraph.php?w=150&hg=1&expId='.$sessionId
							.'&s=1&f='.$field.'&preset='.$preset.''.$urlmres.'"></a>';
				} else {	
					$cdf='<a href="processing/autofocacegraph.php?hg=0&expId='.$sessionId
							.'&f='.$field.'_from_nom'.'&preset='.$preset.''.$urlmres.'">'
							.'<img border="0" src="processing/autofocacegraph.php?w=150&hg=0&expId='.$sessionId
							.'&f='.$field.'_from_nom&preset='.$preset.''.$urlmres.'"></a>';
				}
				$bestctf[$field][$k]['img'] = $cdf;
			}
		}
		echo '<a href="processing/showctfdata.php?Id='.$sessionId.''.$urlmres.'&vd=1">[data]</a>';
		echo '<a href="processing/showctfdata.php?Id='.$sessionId.''.$urlmres.'&vs=1">[sql]</a>';
		$display_keys = array ( 'name', 'nb', 'min', 'max', 'avg', 'stddev', 'img');
		echo displayCTFstats($bestctf, $display_keys);
		} else { echo "Database Error"; }
	} else {
		echo "no CTF information available";
	}
}
?>

</td>
</tr>
<tr>
<td colspan="2">
<?php
echo divtitle("Particles");
$sessionId=$expId;
if ($ptcl && $particle->hasParticleData($sessionId)) {
	$inspectcheck=(($_POST['onlyinspected'] ?? null)=='on') ? 'CHECKED' : '';
	$mselexval=(is_numeric($_POST['mselex'] ?? null)) ? ($_POST['mselex'] ?? null) 
			: (is_numeric($_GET['mselex'] ?? null) ? ($_GET['mselex'] ?? null) : false);
	echo"<FORM NAME='prtl' method='POST' action='".$_SERVER['REQUEST_URI']."'>
	     <INPUT TYPE='CHECKBOX' name='onlyinspected' $inspectcheck onclick='javascript:document.prtl.submit()'>Don't use particles from discarded images<BR>
	     <INPUT CLASS='field' NAME='mselex' TYPE='text' size='5' VALUE='$mselexval'>Minimum correlation value
	     </form>\n";
	$numinspected=$particle->getNumAssessedImages($sessionId);
	echo"Inpected images: $numinspected, ";
	if ($numinspected>0)
		echo'<a href="showinspectdata.php?Id='.$sessionId.'&vd=1">[inspected data]</a>'."\n";
	$display_keys = array ( 'totparticles', 'numimgs', 'min', 'max', 'avg', 'stddev', 'img');
	$particleruns=$particle->getParticleRunIds($sessionId);
	echo $particle->displayParticleStats($particleruns, $display_keys, $inspectcheck, $mselexval);

} 
else {
        echo "no Particle information available";
}

if (defined("ACKNOWLEDGEMENTS")) {
        echo divtitle("Acknowledgements");

        echo "";

        echo opendivbubble();

        echo '<table style="margin=50px; border=1px;" ><tr><td>
        <p style="font-size: 125%">';

        echo ACKNOWLEDGEMENTS;
        echo '</p>
        </td></tr></table>';
        echo "</div>";


        echo "<br/><br/>";
        echo "</td></tr>";
}

?>
</td>
</tr>
</table>
<?php
login_footer();
?>
