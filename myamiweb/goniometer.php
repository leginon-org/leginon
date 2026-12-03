<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */

require_once "inc/admin.inc";

$login_check = $dbemauth->is_logged();
if (privilege('data') < 2)
	redirect(BASE_URL.'accessdeny.php?text=You do not have the privilege to view this page');


$instrumenthosts = $leginondata->getInstrumentHosts();
$validhosts = array();
foreach($instrumenthosts as $host) {
	$models = $leginondata->getGoniometerModelsByHost($host);
	if ($models) $validhosts[] = $host;
}
$selectedhost = (($_POST['host'] ?? null))? ($_POST['host'] ?? null):$validhosts[0];
$selectedmodelId = ($_POST['modelId'] ?? null);
if (!$selectedhost) {
	$models= $leginondata->getAllGoniometerModels();
} else {
$models= $leginondata->getGoniometerModelsByHost($selectedhost);
}
//change selected model if host changes
$in = 0;
foreach($models as $model) {
	if ($model['DEF_id']==$selectedmodelId)
        	$in += 1;
    	else
        	$in +=0;
}
if ($in == 0) $selectedmodelId = $models[0]['DEF_id'];

admin_header();
?>
<h3>View Goniometer</h3>
<form name="goniometerform" method="POST" action="<?php echo $_SERVER['PHP_SELF']; ?>">
<select name="host" onChange="javascript:document.goniometerform.submit()">
<?php
foreach($validhosts as $host) {
	if ($host==$selectedhost)
        	$s='selected';
    	else
        	$s='';
	echo '<option value="'.$host.'" '.$s.' >'.$host.'</option>';
}
?>
</select>

<select name="modelId" onChange="javascript:document.goniometerform.submit()">
<?php
foreach($models as $model) {
	if ($model['DEF_id']==$selectedmodelId)
        	$s='selected';
    	else
        	$s='';
	echo '<option value="'.$model['DEF_id'].'" '.$s.' >'.$model['label'].'</option>';
}
?>
</select>
<input type="submit" value="view">
<?php if($selectedmodelId) {
	$model = $leginondata->getGoniometerModel($selectedmodelId);
	$camera =  $leginondata->getInstrumentInfo($model['REF|InstrumentData|ccdcamera']);
	echo 'Camera: '.$camera[0]['name'];
	if ($selectedhost != $camera[0]['hostname']) echo ' on '.$camera[0]['hostname'];
}
?>
</form>
<?php if($selectedmodelId) { ?>
<img src="goniometergraph.php?Id=<?php echo $selectedmodelId?>">
<?php
}
admin_footer();
?>
