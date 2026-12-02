<?php
require_once "inc/particledata.inc";
require_once "inc/leginon.inc";

$filename = ($_GET['file'] ?? null) ?: false;
$sessionId = ($_GET['expId'] ?? null) ?: false;

//Block unauthorized user
checkExptAccessPrivilege($sessionId,'data');
preg_match("%(.*)config(.*)%", $filename, $reg_match_config);
preg_match("%(.*)dbemauth(.*)%", $filename, $reg_match_auth);

if (empty($reg_match_config) && empty($reg_match_auth)) {
	$sessioninfo = $leginondata->getSessionInfo($sessionId);
	// Only files whose path contains this session's name. The key is 'Name'; reading 'name' gave
	// an empty pattern that matched every path, so any readable file could be downloaded.
	$sessionname = $sessioninfo['Name'] ?? '';
	$reg_match = array();
	if ($sessionname !== '' && $filename && !preg_match('%(^|/)\.\.(/|$)%', $filename))
		preg_match("%(.*)".preg_quote($sessionname, '%')."(.*)%", $filename, $reg_match);

	if ($filename && file_exists($filename) && is_link($filename)) {
		$filename = readlink($filename);
	}

	if ($filename && is_file($filename) && !empty($reg_match))  {
		$size=filesize($filename);
		header("Content-Type: application/octet-stream");
		header("Content-Type: application/force-download");
		header("Content-Type: application/download");
		header("Content-Transfer-Encoding: binary");
		header("Content-Length: $size");
		$basename=basename($filename);
		header("Content-Disposition: attachment; filename=$basename;");
		readfile($filename);
	} else {
		echo "
		<script>
		alert('file: $filename \\n is not available');
		history.go(-1);
		</script>
		";
	}
}
?>
