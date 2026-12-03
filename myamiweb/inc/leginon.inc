<?php

/**
 *	The Leginon software is Copyright under
 *	Apache License, Version 2.0
 *	For terms of the license agreement see
 *	@licence http://leginon.org
 *	@version $Revision: 1.84 $
 *	@version $Id: leginon.inc,v 1.84 2008-02-05 18:16:12 dfellman Exp $
 */
/**
 *	Query definition to access all leginon data
 *
 */

// if the config file is not exist, redirect to setup wizard.
if( !file_exists(dirname(__FILE__).'/../config.php') ){

	$location = 'location:'.$_SERVER['REQUEST_URI'].'setup/index.php';
	header($location);
	exit();
}


require_once dirname(__FILE__).'/../config.php';
require_once "inc/login.inc";
require_once "inc/util.inc";
require_once "inc/xmlapplicationimport.inc";
require_once "inc/mysql.inc";
require_once "inc/path.inc";

class leginondata {

	// between-image timing: a gap longer than this many times the preset's median gap is a pause
	const PAUSE_FACTOR = 20;

	var $mysql;
	var $crlf = "\n";
	var $ffttypes = array('focpow', 'fft');
	var $defaulttypes = array('all', 'atlas', 'exemplar', 'hidden','trash');
	var $manualtype = 'manual';
	var $rcttype = 'rct';
	var $calibrationtables = array (
		'CameraSensitivityCalibrationData',
		'MatrixCalibrationData',
		'PixelSizeCalibrationData',
		'StageModelCalibrationData',
		'StageModelMagCalibrationData',
		'EucentricFocusData'
	);
	var $applicationtables = array (
		'ApplicationData',
		'BindingSpecData',
		'NodeSpecData'
	);
	var $sessions;

	function __construct() {
		$this->mysql = new mysql(DB_HOST, DB_USER, DB_PASS, DB_LEGINON);
		if (!$this->mysql->checkDBConnection()) {
			$this->mysql->dbError();
		}
	}

	function query($q) {
		return $this->mysql->SQLQuery($q);
	}

	function getSQLResult($q) {
		return $this->mysql->getSQLResult($q);
	}

	function getTotalImgs() {
		$q = "SELECT COUNT(DISTINCT `DEF_id`) as i "
			."FROM `AcquisitionImageData`";
		$r = $this->mysql->getSQLResult($q);
		return $r[0]['i'];
	}

	function getTotalSessions() {
		$q = "SELECT COUNT(DISTINCT `DEF_id`) as i "
			."FROM `SessionData`";
		$r = $this->mysql->getSQLResult($q);
		return $r[0]['i'];
	}

	function getLastSessionId() {
		$sessions = $this->getSessions();
		if ((array)$sessions)
			$expId=$sessions[0]['id'];
		return $expId;
	}

	function sessionIdExists($sessions, $sessionId) {
		$sessionId_exists=false;
		if ($sessions)
		foreach ($sessions as $session)
		if (in_array($sessionId, $session)) {
			$sessionId_exists=true;
				break;
		}
		return $sessionId_exists;
	}

	function getSessions($comment="", $projectId=false, $like="", $temId=false, $camId=false) {
		if (isset($this->sessions) and !is_numeric($temId))	{
			return $this->sessions;
		} else {
			$comment="description";
			$wherelike = "";
			if ($like)
				$wherelike = "AND s.`name` LIKE '$like' ";

			$selectcomment = ($comment) ?
					"if (length(s.comment)>0, concat(s.name,' - ',s.comment), s.name)" : "s.name";
			$privilege_level = privilege('data');

			$joinproject = "LEFT JOIN ".DB_PROJECT.".`projectexperiments` AS p "
				."on s.`DEF_id` = p.`REF|leginondata|SessionData|session` ";
			if ($privilege_level > 2 && !is_numeric($projectId)) {
				// save time with one less join when it is not necessary
				$joinproject = ' ';
			}
			if (is_numeric($projectId)) {
				$whereproject = "and p.`REF|projects|project` = ".$projectId." ";
			} else {
				$whereproject = ' ';
			}

			// These two filters, require us to go through each preset, rather than sorting sessions = a bit slow
			if (is_numeric($temId)) {
				$jointem = " ";
				$wheretem = "AND preset.`REF|InstrumentData|tem` = ".$temId." ";
			} else {
				$jointem = ' ';
				$wheretem = ' ';
			}
			if (is_numeric($camId)) {
				$joincam = " ";
				$wherecam = "AND preset.`REF|InstrumentData|ccdcamera` = ".$camId." ";
			} else {
				$joincam = ' ';
				$wherecam = ' ';
			}

			// BASE QUERIES
			$where = "WHERE s.`hidden` != 1 ";
			$q = "SELECT s.DEF_id AS `id`, ".$selectcomment." AS `name`, s.comment AS `comment`, "
				."s.name AS `name_org`, s.`DEF_timestamp` AS `stimestamp` ";

			if (is_numeric($camId) or is_numeric($temId)) {
				// This form of the query is MEDIUM SLOW ~6-15 seconds
				// excludes Sessions without presets
				// These two filters, require us to go through each preset, rather than sorting sessions = SLOW
				$q .= "FROM ".DB_LEGINON.".PresetData AS preset "
					."LEFT JOIN ".DB_LEGINON.".SessionData AS s ON (s.`DEF_id` = preset.`REF|SessionData|session`) ";
				$q .= $jointem.$joincam;
				$where .= $wheretem.$wherecam;
				$grouporder = " "
					."GROUP BY s.`DEF_id` "
					."ORDER BY s.DEF_timestamp DESC ";
			} else {
				// This form of the query is VERY FAST ~0.01 seconds
				// includes Sessions without images saved
				$q .= "FROM ".DB_LEGINON.".SessionData AS s ";
				$grouporder = "ORDER BY s.DEF_timestamp DESC ";
			}

			// add project filter
			if (is_numeric($projectId) or $privilege_level <=2) {
				$q .= $joinproject;
				$where .= $whereproject;
			}

			if ($privilege_level <=2) {
				// add project restriction by user; requires the UNION of two queries
				$userId = getLoginUserId();
				// project owners
				$q1 = " LEFT JOIN ".DB_PROJECT.".`projectowners` AS o "
					."ON p.`REF|projects|project` = o.`REF|projects|project` ";
				$where1 .= " AND o.`REF|leginondata|UserData|user` = ".$userId." ";
				$where1 = $where.$where1.$wherelike;
				$q1 = $q.$q1.$where1.$grouporder;
				// share experiments
				$q2 = " LEFT JOIN ".DB_PROJECT.".`shareexperiments` AS sh "
					."ON ( s.`DEF_id` = sh.`REF|leginondata|SessionData|experiment`) ";
				$where2 = " AND sh.`REF|leginondata|UserData|user` = ".$userId." ";
				$where2 = $where.$where2.$wherelike;
				$q2 = $q.$q2.$where2.$grouporder;
				// combine
				$q = "(".$q1.") UNION (".$q2.") ORDER BY `stimestamp` DESC";
			} else {
				// no filter; show all content
				$q .= $where.$wherelike.$grouporder;
			}
			$this->sessions = $this->mysql->getSQLResult($q);
			return $this->sessions;
		}
	}

	function checkSessionNameExistance($like,$projectId=false) {
		// This is a simpler function than getSessions that will count sessions without image saved as existing.
		// A session with only gain reference images do not have AcquisitionImageData.
		// Mainly used to prevent overwriting existing sessions during image upload
		if ($projectId) {
			$joinproject = "left join ".DB_PROJECT.".`projectexperiments` p "
				."on s.`DEF_id` = p.`REF|leginondata|SessionData|session` ";
			$whereproject = "and p.`REF|projects|project` = ".$projectId." ";
		} else {
			$joinproject = " ";
			$whereproject = " ";
		}
		$q = "select s.* from SessionData s "
			.$joinproject
			."where s.name like '".$like."' "
			.$whereproject;
		$r = $this->mysql->getSQLResult($q);
		return $r;
	}

	function checkSessionReservation($name) {
		$has_SessionReservationData = $this->mysql->isTable('SessionReservationData');
		if ($has_SessionReservationData) {
			$q = "select * from SessionReservationData "
				."where name like '".$name."' order by `DEF_timestamp` DESC limit 1";
			$r = $this->mysql->getSQLResult($q);
			if (is_array($r) && count($r)) {
				return ($r[0]['reserved']) ? true:false;
			} else {
				return false;
			}
		}
	}

	function makeSessionReservation($name) {
		$has_SessionReservationData = $this->mysql->isTable('SessionReservationData');
		if ($has_SessionReservationData) {
			$q = "insert into SessionReservationData (name, reserved)
				values('$name', 1)";
			$result = $this->mysql->SQLQuery($q, true);
		}
		if(!$result)
			return false;
		return true;
	}

	function getSessionInfo($name,$reject_projection=false) {

		if (!is_array($name)) {
			$name = array($name);
		}
		foreach ($name as $n) {
			if (is_numeric($n))
				$ids[] = "s.`DEF_id`='$n'";
			else
				$ids[] = "s.`Name` like '$n'";
		}
		$sqlwhere = "where (".join(" OR ", $ids).")";
		if (false)
		//if ($reject_projection === true)
			// z projection images from tomography is not part of Leginon run.
			// This part of the query is needed to ensure settings is only considered within
			// data collection time frame for reverting settings per session.
			// However, it slows down this general function too much.
			// Therefore, it is only included in the query if asked specifically
            // FIXME: we now use ScopeEMData instead of AcquisitionImageData for
            // sessioninfo, this is no longer meaningful
			$sqlwhere .= " and a.`label`!='projection'";

		$q="select "
		."s.`DEF_id` as SessionId, "
		."s.Name, "
		."s.comment as Purpose, "
		."unix_timestamp(s.`DEF_timestamp`) as `Begin unixTimestamp`,"
		."unix_timestamp(a.`DEF_timestamp`) as `End unixTimestamp`, "
		."s.`DEF_timestamp` as `Begin sqlTimestamp`, "
		."a.`DEF_timestamp` as `End sqlTimestamp`, "
		."date_format(s.`DEF_timestamp`, '%Y-%d-%m %T') as `Begin Time`,"
		."date_format(a.`DEF_timestamp`, '%Y-%d-%m %T') as `End Time`, "
		."sec_to_time((Dayofyear(a.`DEF_timestamp`)-Dayofyear(s.`DEF_timestamp`))*86400-"
		."time_to_sec(s.`DEF_timestamp`)+time_to_sec(a.`DEF_timestamp`)) as `Total Duration`, "
		."s.`Image path`, "
		."u.`DEF_id` as userId, "
		."concat(u.firstname,' ',u.`lastname`) as User "
		."from `SessionData` s "
		."left join UserData u on (u.`DEF_id`=s.`REF|UserData|user`) "
		//New ScopeEMData does not get inserted when image is aligned.
		."left join ScopeEMData a on (a.`REF|SessionData|session`=s.`DEF_id`) "
		.$sqlwhere
		."order by a.`DEF_timestamp` DESC limit 1";
		$sessioninfo = $this->mysql->getSQLResult($q);
		$outputinfo = $this->getInstrument($sessioninfo[0] ?? null,$sqlwhere);
		return $outputinfo;
	}

	function getInstrument($sessioninfo,$sqlwhere) {
		# get multiple scope, camera, and holders used in the session and combined to sessioninfo

		# scope information
		$q="select "
		."i.`DEF_id` as `InstrumentId`, "
		."i.`name`, "
		."i.`hostname`, "
		."i.`description` "
		."from `SessionData` s "
		."left join AcquisitionImageData a on (a.`REF|SessionData|session`=s.`DEF_id`) "
		."left join ScopeEMData sc on (sc.`DEF_id`=a.`REF|ScopeEMData|scope`) "
		."left join InstrumentData i on (i.`DEF_id`=sc.`REF|InstrumentData|tem`) "
		.$sqlwhere
		."group by i.`DEF_id`";
		$scopeinfo = $this->mysql->getSQLResult($q);
		# create strings
		$names = array();
		$ids = array();
		$hosts = array();
		if (!is_array($scopeinfo) || count($scopeinfo)==0) return $sessioninfo;
		foreach ($scopeinfo as $info) {
			$names[] = $info['name'];
			$ids[] = $info['InstrumentId'];
			$hosts[] = ($info['description']) ? $info['description']:$info['hostname'];
		}
		$name_str = implode(', ',$names);
		$scopeid_str = implode(', ',$ids);
		$scopehost_str = implode(', ',$hosts);
		$name_str .= ' - ';

		# camera information
		$q="select "
		."i.`DEF_id` as `InstrumentId`, "
		."i.`name`  "
		."from `SessionData` s "
		."left join AcquisitionImageData a on (a.`REF|SessionData|session`=s.`DEF_id`) "
		."left join CameraEMData c on (c.`DEF_id`=a.`REF|CameraEMData|camera`)"
		."left join InstrumentData i on (i.`DEF_id`=c.`REF|InstrumentData|ccdcamera`)"
		.$sqlwhere
		."group by i.`DEF_id`";
		$camerainfo = $this->mysql->getSQLResult($q);
		# create strings
		$names = array();
		$ids = array();
		if (!is_array($camerainfo) || count($camerainfo)==0) return $sessioninfo;
		foreach ($camerainfo as $info) {
			$names[] = $info['name'];
			$ids[] = $info['InstrumentId'];
		}
		$name_str .= implode(', ',$names);
		$cameraid_str = implode(', ',$ids);

		# Holder information
		$q = "SELECT "
		."gh.`DEF_id` as `HolderId`, "
		."gh.`name` "
		."from `SessionData` s "
		."left join `GridHolderData` gh on (gh.`DEF_id`=s.`REF|GridHolderData|holder`) "
		."left join AcquisitionImageData a on (a.`REF|SessionData|session`=s.`DEF_id`) "
		.$sqlwhere
		."group by gh.`DEF_id`";
		$holderinfo = $this->mysql->getSQLResult($q);
		# create strings
		$names = array();
		$ids = array();
		if (is_array($holderinfo) && count($holderinfo)>0) {
			foreach ($holderinfo as $info) {
				$names[] = $info['name'];
				$ids[] = $info['HolderId'];
			}
			$holder_str = implode(', ',$names);
			$holderid_str = implode(', ',$ids);
		}
		# Add to sessioninfo
		$sessioninfo['Scope Host'] = $scopehost_str;
		$sessioninfo['Instrument'] = $name_str;
		$sessioninfo['InstrumentId'] = $scopeid_str;
		$sessioninfo['CameraId'] = $cameraid_str;
		if ($holder_str) {
			$sessioninfo['Holder'] = $holder_str;
			$sessioninfo['HolderId'] = $holderid_str;
		}
		return $sessioninfo;
	}

	function getNumImages($sessionid) {
		$q="SELECT "
			."COUNT(img.`DEF_id`) AS count "
			."FROM `AcquisitionImageData` AS img "
			."WHERE img.`REF|SessionData|session` = '$sessionid' ";
		//echo $q."<br/>\n";
		$countinfo = $this->mysql->getSQLResult($q);
		return $countinfo[0]['count'];
	}

	function getSessionDuration($sessionid) {
		$q="SELECT "
			."MIN(UNIX_TIMESTAMP(img.`DEF_timestamp`)) AS `start` "
			."FROM `AcquisitionImageData` AS img "
			."WHERE `REF|SessionData|session` = '$sessionid' ";
		$startinfo = $this->mysql->getSQLResult($q);
		$q="SELECT "
			."MAX(UNIX_TIMESTAMP(img.`DEF_timestamp`)) AS `end` "
			."FROM `AcquisitionImageData` AS img "
			."WHERE `REF|SessionData|session` = '$sessionid' ";
		$endinfo = $this->mysql->getSQLResult($q);
		$totalsecs = $endinfo[0]['end'] - $startinfo[0]['start'];
		return $totalsecs;
	}

	function formatDurationColumn($totalsecs) {
		$days = floor($totalsecs/86400.);
		$hours = floor(($totalsecs%86400)/3600.);
		$mins = floor(($totalsecs%3600)/60.);
		$secs = floor($totalsecs%60);
		if ($days > 0)
			return sprintf("%dd : %02dh : %02dm", $days, $hours, $mins);
		elseif ($hours > 0)
			return sprintf("&nbsp;&nbsp;&nbsp;&nbsp; &nbsp; %02dh : %02dm", $hours, $mins);
		return sprintf("&nbsp;&nbsp;&nbsp;&nbsp; &nbsp; &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; &nbsp; %02dm", $mins);
	}

	function formatDuration($totalsecs) {
		$days = floor($totalsecs/86400.);
		$hours = floor(($totalsecs%86400)/3600.);
		$mins = floor(($totalsecs%3600)/60.);
		$secs = floor($totalsecs%60);
		if ($days > 0)
			return sprintf("%d days, %02d hrs, %02d min", $days, $hours, $mins);
		elseif ($hours > 0)
			return sprintf("%d hrs, %02d min", $hours, $mins);
		return sprintf("%d min", $mins);
	}

	function getInstrumentInfo($id) {
		return $this->getDataInfo('InstrumentData', $id);
	}

	function getInstruments() {
		return $this->getAll('InstrumentData');
	}

	function getInstrumentHosts() {
		$hosts = array();
		$instruments = $this->getInstruments();
		if (!is_array($instruments) || count($instruments)==0) return array();
		foreach ($instruments as $instrument) {
			$hosts[] = $instrument['hostname'];
		}
		return array_unique($hosts);
	}

	function getCameras($hostname) {
		$q="select `DEF_id` as id, name from `InstrumentData` "
			." where (type='CCDCamera' or name='SimCCDCamera') and hostname='$hostname'";
		return $this->mysql->getSQLResult($q);
	}

	function getScopes($hostname=false, $real_only=false) {
		$q="select `DEF_id` as id, name, hostname, description from `InstrumentData` "
			." where (cs is not null)";
		if (!empty($hostname)) $q .= " and hostname='$hostname'";
		if (!empty($real_only)) $q .= " and not name like 'Sim%' and not name like 'Appion%' and hidden != 1";
		return $this->mysql->getSQLResult($q);
	}

	function getScopesForSelection() {
		$scopes = $this->getScopes(false,true);
		if ( !is_array($scopes)) return false;
		$allscopes = array('id'=>false,'name'=>'all microscopes', 'description'=>false);
		array_unshift( $scopes, $allscopes);
		return $scopes;
	}

	function getSummary($expId, $presetname=false, $hidden=false) {
	/*
		$q="select if (isnull(p.name), '"
			.$this->manualtype."', p.name) as name, count(a.`DEF_id`) as nb from AcquisitionImageData a "
			." left join PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) "
			." where a.`REF|SessionData|session` = '$expId' "
			." group by p.name ";
	*/
		$hiddenjoin = "";
		$hiddenwhere = "";
		if ($hidden) {
			$hiddenjoin = "left join `ViewerImageStatus` r on (r.`REF|AcquisitionImageData|image`=a.DEF_id) ";
			$hiddenwhere = "and (r.DEF_id is NULL or (r.status <>'hidden' and r.status <> 'trash') ";
		}
		$q="SELECT p.DEF_id as presetId, p.name, count(a.`DEF_id`) as nb, p.magnification "
			.",p.dose, min(p.defocus) as defocusmin, max(p.defocus) as defocusmax"
			." FROM AcquisitionImageData a "
			.$hiddenjoin
			." LEFT JOIN PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) "
			." WHERE a.`REF|SessionData|session` = '$expId' "
			.$hiddenwhere
			." ";
		if ($presetname) $q .= "AND p.name = '$presetname' ";
		$q.=" GROUP BY p.name "
			." ORDER BY p.magnification ";
		return $this->mysql->getSQLResult($q);
	}

	function getImageInfoFromPreset($presetId) {
		$q = 'SELECT DEF_id '
			.' FROM AcquisitionImageData AS i '
			.' WHERE i.`REF|PresetData|preset` = '.$presetId
			.' ORDER BY RAND() LIMIT 1';
		$imgIds = $this->mysql->getSQLResult($q);
		$imgId = $imgIds[0]['DEF_id'];
		$imageinfo = $this->getImageInfo($imgId);
		return $imageinfo;
	}

	function getAllPresetData($presetId) {
		$q = 'SELECT * '
			.' FROM PresetData AS p '
			.' WHERE p.DEF_id = '.$presetId
			.' LIMIT 1';
		$datas = $this->mysql->getSQLResult($q);
		return $datas[0];
	}

	function getMinMaxDefocusForPreset($presetName, $sessionId) {
		$q = 'SELECT MIN(s.defocus) AS mindef, MAX(s.defocus) AS maxdef'
			.' FROM AcquisitionImageData AS i '
			.' LEFT JOIN ScopeEMData AS s '
			.' ON (s.DEF_id = i.`REF|ScopeEMData|scope`) '
			.' LEFT JOIN PresetData AS p '
			.' ON (p.DEF_id = i.`REF|PresetData|preset`) '
			." WHERE p.`name` = '".$presetName."'"
			.' AND p.`REF|SessionData|session` = '.$sessionId;
		$datas = $this->mysql->getSQLResult($q);
		return $datas[0];
	}

	function getUsers($order=null) {
		return $this->getAll('UserData', $order);
	}

	function addUser($data) {
	}

	function getAdminUserId(){
		$sql = 'SELECT `DEF_id` from `UserData` where `username` like "administrator" or "Administrator"';
		$results = $this->mysql->getSQLResult($sql);
		return $results[0]['DEF_id'];
	}

	function getGroups($order=null) {
		return $this->getAll('GroupData', $order);
	}

	function getComments($sessionId, $type='rt') {
		$q="select "
			."date_format(c.`timestamp`, '%Y-%d-%m %T') as `timestamp`,"
			."c.name, c.comment "
			."from `viewer_comment` c "
			."where `sessionId` = '$sessionId' and `type` = '$type' "
			." ";
		return $this->mysql->getSQLResult($q);
	}

	function getSessionName($sessionId) {
		$q="select "
			."name from SessionData "
			."WHERE DEF_id ='$sessionId' ";
		$results = $this->mysql->getSQLResult($q);
		return $results[0]['name'];
	}

	function updateSessionPurpose($sessionId, $comment) {
		// update Session description without changing timestamp
		if ($sessionId ) {
			$q = "select `DEF_timestamp` from SessionData "
				." where `DEF_id`=".$sessionId." ";
			$r = $this->mysql->getSQLResult($q);
			if ($r && $comment) {
				$data = array('DEF_timestamp'=>$r[0]['DEF_timestamp'],'comment'=>$comment);
				$this->mysql->SQLUpdate('SessionData', $data, array('DEF_id'=>$sessionId));
			}
		}
	}

	function getImageComment($imageId, $type='rt') {
		$q="select "
			."comment "
			."from `ImageCommentData` "
			."where `REF|AcquisitionImageData|image` = '$imageId' "
			." ";
		$result = $this->mysql->getSQLResult($q);
		if ($result) return $result[0]['comment'];
	}

	function updateImageComment($sessionId, $imageId, $comment) {
		// insert of update ImageComment
		$table = 'ImageCommentData';
		if ($imageId ) {
			$q = "select * from ".$table." "
				." where `REF|AcquisitionImageData|image`=".$imageId." ";
			$r = $this->mysql->getSQLResult($q);
			if ($comment) {
					$data = array('comment'=>$comment);
				if ($r) {
					$this->mysql->SQLUpdate('ImageCommentData', $data, array('DEF_id'=>$r[0]['DEF_id']));
				} else {
					$data['REF|AcquisitionImageData|image'] = $imageId;
					$data['REF|SessionData|session'] = $sessionId;
					$this->mysql->SQLInsert($table, $data);
				}
			}
		}
	}

	function getDatalabels($sessionId) {
		$q="select distinct label FROM AcquisitionImageData a "
			." where a.`REF|SessionData|session` = '$sessionId'";
		return $this->mysql->getSQLResult($q);
	}

	function getDataTypes($sessionId, $allpresets=true) {
		$q="select distinct name, magnification FROM AcquisitionImageData a "
			." left join PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) "
			." where a.`REF|SessionData|session` = '$sessionId' "
			." group by name, magnification "
			." order by magnification";
		$Rdatatypes = $this->mysql->getSQLResult($q);
		$datatypes = array();
		if ($Rdatatypes)
			foreach ($Rdatatypes as $d) {
				if ($d['name'])
					$datatypes[]=$d['name'];
		}
		if ($allpresets)
			$datatypes[]=$this->manualtype;
		return $datatypes;
	}

	function getDataTypesOrderedByImagingSize($sessionId) {
		/* Special getDataType used to get atlas.  Need to sort
			the preset by pixel size. since lower magnification is not
			always the image with lowest imaging area with multiple camera.
		*/
		$q="select distinct name, magnification, p.`DEF_id` as pid FROM AcquisitionImageData a "
			." left join PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) "
			." where a.`REF|SessionData|session` = '$sessionId' "
			." group by name, magnification "
			." order by magnification";
		$Rdatatypes = $this->mysql->getSQLResult($q);

		$pmpix = array();
		//code $pmpix in pico meter with leading zeroes so it is easier to sort and decode
		foreach ($Rdatatypes as $d) {
			$q = "select p.name as name, ppi.pixelsize*p.`SUBD|dimension|x`*p.`SUBD|binning|x`*1e12 as pixelsize from PresetData p "
				."cross join PixelSizeCalibrationData ppi on "
				."(p.`REF|InstrumentData|tem`= ppi.`REF|InstrumentData|tem` and "
				."p.magnification = ppi.magnification and "
				."p.`REF|InstrumentData|ccdcamera` = ppi.`REF|InstrumentData|ccdcamera` "
				."and ppi.`DEF_timestamp` < p.`DEF_timestamp` ) "
				."where p.`DEF_id`=".$d['pid']." order by ppi.`DEF_timestamp` DESC limit 1; ";
			$results = $this->mysql->getSQLResult($q);
			//code $pmpix in pico meter with leading zero so it is easier to sort and decode
			$pmpix[] = sprintf('%012d', (int) $results[0]['pixelsize']).'|'.$d['name'];
		}
		rsort($pmpix);
		$datatypes = array();
		foreach ($pmpix as $a) {
			$bits = explode('|',$a);
			$datatypes[] = $bits[1];
		}
		return $datatypes;
	}

	function getTruePresets($sessionId) {
		return $this->getDataTypes($sessionId, false);
	}

	function getAllDatatypes($sessionId) {
		$defaulttypes = $this->defaulttypes;
		if (privilege('data') < 2) $defaulttypes = array_diff($defaulttypes,array('hidden','trash'));
		$types = $this->getDataTypes($sessionId);
		return array_merge($defaulttypes, $types);
	}

	function getIsAutoSession($sessionId) {
		$has_AutoSessionData = $this->mysql->isTable('AutoSessionData');
		if (!$has_AutoSessionData) return false;
		$q="select * from AutoSessionData "
			."where `REF|SessionData|session` = '$sessionId' ";
		$r = $this->mysql->getSQLResult($q);
		$is_auto = (is_array($r) && count($r) > 0) ? true:false;
		return $is_auto;
	}

	function hasManualImages($sessionId) {
		$q="select * from AcquisitionImageData "
			."where `REF|SessionData|session` = '$sessionId' "
			."and `REF|PresetData|preset` is null ";
		$r = $this->mysql->getSQLResult($q);
		$has_manual = (is_array($r) && count($r) > 0) ? true:false;
		return $has_manual;
	}

	function getImageStat($name) {
		if (!$name)
			return false;
		$sqljoin = "LEFT JOIN `AcquisitionImageData` AS `a` "
				."ON (`a`.`DEF_id`=`s`.`REF|AcquisitionImageData|image`) ";
		$sqlwhere = "a.`MRC|image`='$name' ";
		if (is_numeric($name)) {
			$sqljoin = "";
			$sqlwhere = "s.`REF|AcquisitionImageData|image`='$name' " ;
		}
		$q="SELECT "
		."`s`.`min`, `s`.`max`, `s`.`stdev`, `s`.`mean` "
		."FROM "
		."`AcquisitionImageStatsData` AS `s` "
		.$sqljoin
		."WHERE "
		.$sqlwhere;
		return $this->mysql->getSQLResult($q);
	}

	function getFilenames($sessionId, $name="", $table="AcquisitionImageData") {
		$has_ViewerImageStatus = $this->mysql->isTable('ViewerImageStatus');
		$has_PresetData = $this->mysql->isTable('PresetData');
		$sessionwhere = "a.`REF|SessionData|session`='$sessionId' ";
		$sessionjoin = "";
		$defaultname = "";
		if (!is_numeric($sessionId)) {
			$sessionwhere = "s.`Name` like '$sessionId' ";
			$sessionjoin = "left join SessionData s on (s.`DEF_id`=a.`REF|SessionData|session`) ";
		}
		if (in_array($name, $this->defaulttypes)) {
			$defaultname=$name;
			$name="";
		}
			$hiddenjoin = "left join `ViewerImageStatus` r on (r.`REF|AcquisitionImageData|image`=a.DEF_id) ";
			if ($has_ViewerImageStatus)
				$hiddenjoin .= "left join `ViewerImageStatus` ir on (ir.`REF|AcquisitionImageData|image`=a.DEF_id) ";
		if ($defaultname=="trash" || $defaultname=="hidden" || $defaultname=="exemplar") {
			$hiddenwhere = "and ((r.DEF_id is not null and r.status='$defaultname') ";
			if ($has_ViewerImageStatus)
				$hiddenwhere .= "or (ir.`DEF_id` is not null and ir.status='$defaultname')";
			$hiddenwhere .=")";
		} else {
			$hiddenwhere = "and ((r.DEF_id is NULL or (r.status <>'hidden' and r.status <>'trash')) ";
			if ($has_ViewerImageStatus)
				$hiddenwhere .= "and (ir.`DEF_id` is NULL or (ir.status <>'hidden' and ir.status <> 'trash'))";
			$hiddenwhere .=") ";
		}

		$joinPreset="";
		if ($has_PresetData){
			$joinPreset = " left join PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) ";
		}

		if (in_array($name, $this->ffttypes)) {
		$q = "select a.`DEF_id` as `id`, f.`MRC|Image` as `name` "
				." from `$table` a "
				.$joinPreset
				." left join AcquisitionFFTData f on (f.`REF|AcquisitionImageData|source`=a.`DEF_id`) "
				.$sessionjoin
				.$hiddenjoin
				." where "
				.$sessionwhere
				." and f.`MRC|Image`<>'NULL' "
				.$hiddenwhere
				." order by a.`DEF_id` DESC ";
		} else {
		$q = "select a.`DEF_id` as `id`, a.`MRC|Image` as `name` "
			." from `$table` a "
			.$joinPreset
			.$sessionjoin
			.$hiddenjoin
			." where "
			.$sessionwhere
			.$hiddenwhere;

			if ($name) {
				if ($name == $this->manualtype)
					$q .=" and p.name is null ";
				else
					$q .=" and p.name = '$name' ";
			}
				// Order by ScopeEMData keeps derived images with the original
				$q .=" order by a.`REF|ScopeEMData|scope` DESC, a.`DEF_id` DESC ";
		}
		$filenames = $this->mysql->getSQLResult($q);
		return $filenames;
	}

	function getPresetFromSessionId($sessionId, $preset) {
		$q="SELECT "
		."`p`.`DEF_id`, `p`.`DEF_timestamp`, "
		."`p`.`name`, `p`.`magnification`, `p`.`spot size`, `p`.`intensity`, "
		."`p`.`SUBD|image shift|x`, `p`.`SUBD|image shift|y`, "
		."`p`.`SUBD|beam shift|x`, `p`.`SUBD|beam shift|y`, "
		."`p`.`defocus`, "
		."`p`.`defocus range min`, `p`.`defocus range max` "
		."FROM `PresetData` p "
		."WHERE "
		."`p`.`REF|SessionData|session`=".$sessionId
		." and `p`.`name`='".$preset."' ";

		return $this->mysql->getSQLResult($q);
	}

	function getPresets($fileId, $presets=array('mag','defocus','pixelsize','dose')) {
				$sqljoin=array();
		if (!$presetfields = $this->mysql->getFields('PresetData'))
			return array();
		if (!is_array($presets) || !$fileId)
			return false;
		if (in_array('tilt', $presets))
			$sqlselect[]="DEGREES(scope.`SUBD|stage position|a`) AS tilt";
		if (in_array('mag', $presets))
			$sqlselect[]="scope.magnification as mag";
		if (in_array('defocus', $presets)) {
			$emtargetId= $this->getId(
					array('DEF_id' => $fileId),
					'AcquisitionImageData',
					'REF|EMTargetData|emtarget'
					);
			if ($emtargetId) {
				$sqlselect[]="scope.defocus-em.`delta z` as `defocus`";
				$sqljoin[]="left join `EMTargetData` em "
				."on (em.`DEF_id` = a.`REF|EMTargetData|emtarget`)";
			} else {
				$sqlselect[]="scope.defocus";
			}
		}
		if (in_array('pixelsize', $presets))
			$sqlselect[]="pi.pixelsize";
		if (in_array('dose', $presets) && in_array('dose', $presetfields))
			$sqlselect[]="p.dose";
		if (in_array('exposure time', $presets) && in_array('exposure time', $presetfields))
			$sqlselect[]="p.`exposure time`";
		$sqlselectstr=implode(', ',$sqlselect);
		$sqljoinstr=implode(', ',$sqljoin);
		$q='
		select '.$sqlselectstr.'
		from (AcquisitionImageData a , PixelSizeCalibrationData pi)
			left join ScopeEMData scope on (scope.`DEF_id`=a.`REF|ScopeEMData|scope`)
			left join CameraEMData c on (a.`REF|CameraEMData|camera`=c.`DEF_id`)
		'
		.' left join PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) '
		.$sqljoinstr
		.' where (scope.`REF|InstrumentData|tem`=pi.`REF|InstrumentData|tem`
				and scope.magnification = pi.magnification
				and c.`REF|InstrumentData|ccdcamera`=pi.`REF|InstrumentData|ccdcamera`
				and pi.`DEF_timestamp` < a.`DEF_timestamp` )
				and a.`DEF_id` = '.$fileId.'
		order by pi.`DEF_timestamp` desc limit 1
		';
		$preset = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $preset;
	}

	function getPresetFromImageId($imageId) {
		$q	="SELECT "
			."`p`.`DEF_id`, `p`.`DEF_timestamp`, `s`.`DEF_id` as sessionId, `s`.`name` as session, "
			."`p`.`name`, `p`.`magnification`, `p`.`spot size`, `p`.`intensity`, "
			."`p`.`SUBD|image shift|x`, `p`.`SUBD|image shift|y`, `p`.`SUBD|beam shift|x`, "
			."`p`.`SUBD|beam shift|y`, `p`.`defocus`, `p`.`SUBD|dimension|x`, "
			."`p`.`SUBD|dimension|y`, `p`.`SUBD|binning|x`, `p`.`SUBD|binning|y`, "
			."`p`.`SUBD|offset|x`, `p`.`SUBD|offset|y`, `p`.`exposure time`, "
			."`p`.`removed`, `p`.`hasref`, `p`.`dose`, `p`.`number`, "
			."`p`.`REF|InstrumentData|tem`, `p`.`REF|InstrumentData|ccdcamera` "
			."FROM "
			."`AcquisitionImageData` AS `a` "
			."LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
			."LEFT JOIN `SessionData` AS `s` ON (`s`.`DEF_id`=`a`.`REF|SessionData|session`) "
			."WHERE `a`.`DEF_id` = '$imageId' ";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $r;
	}


	function getLastFilenameId($sessionId) {
		if(empty($sessionId))
			return NULL;

		$q = "select `DEF_id` as `id` from AcquisitionImageData "
			." where `REF|SessionData|session`='$sessionId' "
			." order by `DEF_timestamp` desc limit 1 ";
		$RfileInfo = $this->mysql->SQLQuery($q);
		if ($RfileInfo === false) return array();
		$fileInfo = mysqli_fetch_array($RfileInfo);
		return $fileInfo['id'];
	}

	function getImagePath($sessionId) {
		if(empty($sessionId))
			return NULL;

		$q = "select `image path` as path from `SessionData` "
				." where `DEF_id`='$sessionId' ";
		$Rpath=$this->mysql->SQLQuery($q);
		$path = mysqli_fetch_array($Rpath);
		return Path::formatPath($path['path']);
	}

	function getImagePathFromImageId($imageId) {
		$q = "select `REF|SessionData|session` as sessionId from AcquisitionImageData "
			."where `DEF_id`=$imageId";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $this->getImagePath($r['sessionId'] ?? null);
	}

	function getPolarTransformInfo($imageId) {
	}

	function getLogPolarTransformImageRef($imageId) {
		$q="SELECT "
		."`a`.`DEF_id`, `a`.`filename`, `g`.`grid ID`, `g`.`insertion`, `t`.`number` "
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `GridData` AS `g` ON (`g`.`DEF_id`=`a`.`REF|GridData|grid`) "
		."LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."LEFT JOIN `AcquisitionImageTargetData` AS `t` ON "
		."(`t`.`DEF_id`=`a`.`REF|AcquisitionImageTargetData|target`) "
		."WHERE `a`.`DEF_id`=".$imageId;
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		$gridId = $r['grid ID'];
		$insertion = $r['insertion'];

		$q="SELECT "
		."`a`.`DEF_id` as `id`, `a`.`filename`, `g`.`grid ID`, `g`.`insertion`, `t`.`number` "
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `GridData` AS `g` ON (`g`.`DEF_id`=`a`.`REF|GridData|grid`) "
		."LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."LEFT JOIN `AcquisitionImageTargetData` AS `t` ON "
		."(`t`.`DEF_id`=`a`.`REF|AcquisitionImageTargetData|target`) "
		."WHERE `g`.`grid ID`=".$gridId." AND "
		."`t`.`number`=0 AND "
		."`g`.`insertion`>$insertion";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		$id = $r['id'];
		return $id;
	}

	function findField($name) {
		$result = $this->mysql->SQLQuery("SHOW TABLES");
		while($row = mysqli_fetch_row($result))
			$tables[] = $row[0];
	}

	function getId($where_fields=array(), $table = "AcquisitionImageData", $id="DEF_id") {
		// --- return id from specified table. $where_fields is an array
		// containing the "where" condition:
		//	field1=>value1, field12=>value2, ...
		$parameters['table']=$table;
		$parameters['where']=$where_fields;
		$parameters['id']=$id;
		return $this->mysql->getId($parameters);
	}

	function getAll($table, $order=null) {

		$q = "select * from `$table`";

		if(!empty($order)){
			$q .= " order by $order";
		}
		return $this->mysql->getSQLResult($q);
	}

	function getDataInfo($table, $id, $fields=array()) {
		if (!$table)
			return false;
		if($id == NULL){
			return false;
		}
		$data = array();
		$formated_fields = array();
		$acq_fields = $this->mysql->getFields($table);
		foreach ($acq_fields as $f) {
			if (is_array($fields) && !empty($fields)) {
				if (!in_array($f, $fields))
					continue;
			}
			$f = ($f=='DEF_timestamp') ? "UNIX_TIMESTAMP(`$f`) as `date`" : "`$f`";
			$formated_fields[] = $f;
		}
		$str_fields = implode(', ', $formated_fields);
		$q = 'select '.$str_fields.' from `'.$table.'`'
			.' where `DEF_id`="'.$id.'"';
		$R = $this->mysql->SQLQuery($q);
		while ($r = mysqli_fetch_array($R, MYSQLI_ASSOC))
			$data[] = $r;
		return $data;
	}

	function getImageAtlas($sessionId) {
		$q = "select `MRC|image` as filename from `MosaicImageData` where "
			." `REF|SessionData|Session` =\"$sessionId\" ";
		$RfileInfo = $this->mysql->SQLQuery($q);
		$fileInfo = mysqli_fetch_array($RfileInfo);
		return $fileInfo['filename'];
	}

	function getImageList($id) {
		$q="SELECT "
		."`a`.`REF|ImageListData|list` as `list`"
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."WHERE `a`.`DEF_id`=$id";
		$R = ($this->mysql->getSQLResult($q))[0] ?? null;

		$q="SELECT "
		."`a`.`DEF_id` as `id` "
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."WHERE `a`.`REF|ImageListData|list`=".$R['list'];
		$r = $this->mysql->getSQLResult($q);
		$l=array();
		if (is_array($r))
		foreach($r as $ids) {
			$l[] = $ids['id'];
		}
		return $l;

	}

	function getMosaicImages($id) {
		$listId = $this->getId(
				array('REF|AcquisitionImageData|image' => $id),
				'MosaicTileData',
				'REF|ImageListData|list'
				);
		$r= $this->getId(
				array( 'REF|ImageListData|list' => $listId),
				'MosaicTileData',
				'REF|AcquisitionImageData|image'
				);
		return $r;
	}

	function getRCTfilename($imageId) {
		// --- return RCT filename for a given imageId
		// --- return empty string for no match
		$q="SELECT "
			."a2.DEF_id, a2.`MRC|image` AS filename "
			."FROM AcquisitionImageData AS a1 "
			."LEFT JOIN AcquisitionImageData AS a2 "
			."ON (a1.`REF|TiltSeriesData|tilt series`=a2.`REF|TiltSeriesData|tilt series` "
			."AND a1.DEF_id<>a2.DEF_id) "
			."LEFT JOIN PresetData AS p1 "
			."ON (a1.`REF|PresetData|preset`=p1.`DEF_id`) "
			."LEFT JOIN PresetData AS p2 "
			."ON (a2.`REF|PresetData|preset`=p2.`DEF_id`) "
			."WHERE a1.DEF_id=$imageId "
			."AND p1.`name`=p2.`name` ";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		if ($r['filename']) {
			return $r['filename'];
		}
		// --- FOR OLDER RCT RUN --- //
		$info=$this->getImageInfo($imageId);
		$name = $info['filename'];
		$p=$info['preset'];
		$pp=$info['parentpreset'];

		// --- change pattern based on parent's preset
		$pattern = ($pp) ? '/'.$pp.'_(\d+)_(.*)'.$p.'_(\d+)/' :
											'/'.$p.'_(\d+)/';
		if (!preg_match($pattern, $name, $result)) {
			// ---try new
			return $this->getRCTfilename_new($imageId);
		}
		$split='/'.$result[0].'/';
		$replacement = ($pp) ? $pp.'_'
									.sprintf("%02d", $result[1]+1)
									.'_'.$result[2]
									.$p.'_'
									.sprintf("%02d", $result[3]+1) :
									$p.'_'.sprintf("%02d", $result[1]+1);

		$rctfilename=preg_replace($split, $replacement, $name);
		return $rctfilename;
	}

	function getRCTfilename_new($id) {
		$info=$this->getImageInfo($id);
		$name = $info['filename'];
		$p=$info['preset'];
		$pp=$info['parentpreset'];

		if ($pp) {
			$pattern = '/'.$pp.'_v(\d+)_(.*)'.$p.'_v(\d+)_(\d+)/';
		}else
			$pattern = '/'.$p.'_v(\d+)_(\d+)/';

		if (!preg_match($pattern, $name, $result)) {
			// ---try one more
			return $this->getRCTfilename_onemore($id);
		}
		$split='/'.$result[0].'/';
		if ($pp)
		$replacement = $pp.'_v00'
									.'_'.$result[2]
									.$p.'_v00_'
									.sprintf("%02d", $result[4]+1);
		else
		$replacement = $p.'_v00_'
									.sprintf("%02d", $result[2]+1);

		$rctfilename=preg_replace($split, $replacement, $name);
		$rctfilename=preg_replace('/v(\d+)/', 'v__', $rctfilename);
		return $rctfilename;
	}

	function getRCTfilename_onemore($id) {
		$info=$this->getImageInfo($id);
		$name = $info['filename'];
		$p=$info['preset'];
		$pp=$info['parentpreset'];

		if ($pp) {
			$pattern = '/'.$pp.'_v(\d+)_(.*)'.$p.'_(\d+)/';
		}else
			$pattern = '/'.$p.'_v(\d+)_(\d+)/';

		if (!preg_match($pattern, $name, $result))
			return "";
		$split='/'.$result[0].'/';
		if ($pp)
		$replacement = $pp.'_v00'
									.'_'.$result[2]
									.$p.'_'
									.sprintf("%02d", $result[4]+1);
		else
		$replacement = $p.'_'
									.sprintf("%02d", $result[2]+1);

		$rctfilename=preg_replace($split, $replacement, $name);
		$rctfilename=preg_replace('/v(\d+)/', 'v__', $rctfilename);
		return $rctfilename;
	}

	function getFilename($name,$sessionId=null) {
		$sqlwhere = (is_numeric($name)) ? "where `DEF_id`='$name' "
				: "where `MRC|image` like '$name' ";
		if ($sessionId) {
			$sqlwhere.="and `REF|SessionData|session`=".$sessionId;
		} else {
			// escape if neither is passed.
			if (empty($name)) {
				return array();
			}
		}
		$q = "select `DEF_id` as id, `MRC|image` as filename, `REF|SessionData|session` as sessionId from `AcquisitionImageData` "
			.$sqlwhere;
		$filenames = $this->mysql->getSQLResult($q);
		return $filenames;
	}

	function getFilenameFromId($id, $prepend_path=false) {
			$filename = ($this->getFilename($id))[0] ?? null;
			$path = ($prepend_path) ? $this->getImagePath($filename['sessionId'] ?? null) : "";
			return $path.($filename['filename'] ?? '');
	}

	function getCalibrationIds($calibration, $scopeId=false, $cameraId=false, $limit='', $type='') {
		$calibration_fields = $this->mysql->getFields($calibration);
		if (in_array('type', $calibration_fields) && $type) {
			$where[] = "cal.`type`='$type'";
		}

		if ($where)
			$sql_where = "where ".implode(' AND ', $where)." ";
		if ($limit)
			$sql_limit = " limit $limit ";

		$select = "cal.`DEF_id` as id ";
		$order = "order by cal.`DEF_id` DESC ";

		if (in_array('axis', $calibration_fields)) {
			$q = "select distinct axis from `$calibration` cal $sql_where";
			$axis = $this->mysql->getSQLResult($q);
			if ($axis)
				foreach ($axis as $a) {
					$where_axis[] = "cal.`axis`= '".$a['axis']."'";
				}
			if ($where_axis)
				$where[] = '('.implode(' OR ', $where_axis).')';

			$select = "max(cal.`DEF_id`) as id ";
			$group[] = 'cal.`axis`';
			$sql_limit = " ";
		}

		if (in_array('magnification', $calibration_fields)) {
			$q = "select distinct magnification from `$calibration` cal $sql_where";
			$mags = $this->mysql->getSQLResult($q);
			if ($mags)
				foreach ($mags as $mag) {
					$where_mags[] = "cal.magnification = '".$mag['magnification']."'";
				}
			if ($where_mags)
				$where_mag = implode(' OR ', $where_mags);
			$where[] = ' ('.$where_mag.') ';
			$group[] = 'cal.`magnification`';
			$select = "max(cal.`DEF_id`) as id, cal.`magnification` ";
			$order = "order by cal.`magnification` DESC ";
			$sql_limit = " ";
		}


		if (in_array('REF|InstrumentData|tem', $calibration_fields) && is_numeric($scopeId))
			$where[]="cal.`REF|InstrumentData|tem`=$scopeId";

		if (in_array('REF|InstrumentData|ccdcamera', $calibration_fields) && is_numeric($cameraId))
			$where[]="cal.`REF|InstrumentData|ccdcamera`=$cameraId";

		if ($where)
			$sql_where = "where ".implode(' AND ', $where)." ";

		if ($group)
			$sql_group = "group by ".implode(', ', $group)." ";

		$q = "select "
			.$select
			."from ".$calibration." cal "
			.$sql_where
			.$sql_group
			.$order
			.$sql_limit;

		return $this->mysql->getSQLResult($q);
	}

	function itransform($imgId, $type) {
		$m = $this->getImageMatrixCalibration($imgId, $type);
		$matrix = matrix($m['a11'],$m['a12'],$m['a21'],$m['a22']);
		$presetId=$this->getId(
				array('DEF_id'=>$imgId),
				'AcquisitionImageData',
				'REF|PresetData|preset');
		$scopeId=$this->getId(
				array('DEF_id'=>$imgId),
				'AcquisitionImageData',
				'REF|ScopeEMData|scope');
		$cameraId=$this->getId(
				array('DEF_id'=>$imgId),
				'AcquisitionImageData',
				'REF|CameraEMData|camera');
		list($cameraInfo)=$this->getDataInfo('CameraEMData', $cameraId);
		list($scopeInfo)=$this->getDataInfo('ScopeEMData', $scopeId);
		list($presetInfo)=$this->getDataInfo('PresetData', $presetId);
		$binx = $cameraInfo['SUBD|binning|x'];
		$biny = $cameraInfo['SUBD|binning|y'];
		switch ($type) {
			case 'stage position':
				$vector = array($scopeInfo['SUBD|stage position|x'],
					$scopeInfo['SUBD|stage position|y']);
				break;
			case 'image shift':
				$vector = array($scopeInfo['SUBD|image shift|x'],
					$scopeInfo['SUBD|image shift|y']);
				break;
		}
		$matrix_inv = matrix_inverse($matrix);
		$pixvect = matrix_multiply($matrix_inv, $vector);
		$pixpermeterx = hypot($matrix_inv[1][1], $matrix_inv[2][1]);
		$pixpermetery = hypot($matrix_inv[1][2], $matrix_inv[2][2]);
		$transform['angle']=$m['angle'];
		$transform['pixvect']=array(	'row'=>$pixvect[1]/$biny,
						'col'=>$pixvect[2]/$binx);
		$transform['pixpermeter']=array('x'=>$pixpermeterx, 'y'=>$pixpermetery);
		return $transform;

	}

	function getCalibrations($calibration, $scopeId=false, $cameraId=false, $limit='', $type='') {
		$Ids = $this->getCalibrationIds($calibration, $scopeId, $cameraId, $limit, $type);
		if ($Ids) {
			foreach ($Ids as $id)
				if ($id=$id['id'])
					$where_ids[] = "cal.`DEF_id` = '".$id."'";
			if ($where_ids)
				$sql_where = "where ".implode(' OR ', $where_ids)." ";
		}
		$calibration_fields = $this->mysql->getFields($calibration);
		if (in_array('magnification', $calibration_fields)) {
			$order = " order by cal.`magnification` DESC ";
		} else {
			$order = " order by cal.`DEF_id` DESC ";
		}

		$q = "select "
			."cal.* "
			."from ".$calibration." cal "
			.$sql_where
			.$order;
		if ($sql_where)
			return $this->mysql->getSQLResult($q);
		else
			return array();
	}

	function getImageMatrixCalibration($imgId, $type='image shift', $mag_depend=true) {
		if ($mag_depend) {
			$mag_where = ""
				."and "
				."scope.magnification = mcal.magnification ";
		} else {
			$mag_where = " ";
		}
		$q = "select "
			."mcal.`DEF_id`, "
			."mcal.`DEF_timestamp`, "
			."a.`DEF_timestamp`, "
			."mcal.`ARRAY|matrix|1_1` as `a11`,"
			."mcal.`ARRAY|matrix|1_2` as `a12`,"
			."mcal.`ARRAY|matrix|2_1` as `a21`,"
			."mcal.`ARRAY|matrix|2_2` as `a22`,"
			."mcal.`type` as `type`,"
			."atan2(mcal.`ARRAY|matrix|1_1`, mcal.`ARRAY|matrix|2_1`) as angle "
			."from (AcquisitionImageData a, MatrixCalibrationData mcal) "
			."left join ScopeEMData scope on (scope.`DEF_id`=a.`REF|ScopeEMData|scope`) "
			."left join CameraEMData c on (a.`REF|CameraEMData|camera`=c.`DEF_id`) "
			."where "
			."scope.`REF|InstrumentData|tem`=mcal.`REF|InstrumentData|tem` "
			."and "
			."c.`REF|InstrumentData|ccdcamera`=mcal.`REF|InstrumentData|ccdcamera` "
			.$mag_where
			."and "
			."scope.`high tension` = mcal.`high tension` "
			."and "
			."mcal.`type`='".$type."' "
			."and "
			."mcal.`DEF_timestamp` < a.`DEF_timestamp` "
			."and "
			."a.`DEF_id` ='".$imgId."' "
			."order by mcal.`DEF_id` desc limit 1";

		$parent = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $parent;
	}

	function getMatrixCalibration($type, $limit="") {
		if ($limit)
			$limit = " limit ".$limit;
		$q = "select "
			."unix_timestamp(mcal.`DEF_timestamp`) as `unixtimestamp`,"
			."date_format(mcal.`DEF_timestamp`, '%Y-%d-%m %T') as `timestamp`,"
			."mcal.type as type, "
			."mcal.`ARRAY|matrix|1_1` as `a11`, "
			."mcal.`ARRAY|matrix|1_2` as `a12`, "
			."mcal.`ARRAY|matrix|2_1` as `a21`, "
			."mcal.`ARRAY|matrix|2_2` as `a22`, "
			."atan2(mcal.`ARRAY|matrix|1_1`, mcal.`ARRAY|matrix|2_1`) as angle "
			."from MatrixCalibrationData mcal "
			."where "
			."mcal.`DEF_timestamp`>'20040222000000' and "
			."mcal.`type`='".$type."' "
			."order by mcal.`DEF_id` ".$limit;

		$Rparent = $this->mysql->SQLQuery($q);
		return $Rparent;
	}

	function getAllMatrixCalibrations() {
		$q = "select "
			."date_format(mcal.`DEF_timestamp`, '%Y-%d-%m %T') as `timestamp`,"
			."mcal.type as type, "
			."mcal.`ARRAY|matrix|1_1` as `a11`, "
			."mcal.`ARRAY|matrix|1_2` as `a12`, "
			."mcal.`ARRAY|matrix|2_1` as `a21`, "
			."mcal.`ARRAY|matrix|2_2` as `a22`, "
			."atan2(mcal.`ARRAY|matrix|1_1`, mcal.`ARRAY|matrix|2_1`) as angle "
			."from MatrixCalibrationData mcal "
			."where "
			."1 "
			."order by mcal.`type`, mcal.`DEF_timestamp` "
			."";

		$Rparent = $this->mysql->SQLQuery($q);
		return $Rparent;
	}

	function getMatrixCalibrationTypes() {
		$q="select "
		."distinct mcal.`type` "
		."from MatrixCalibrationData mcal";
		if (!$types=$this->mysql->getSQLResult($q))
			$types = array();
		return $types;
	}

	function getIsMagDependentMatrix($mtype) {
		return (substr($mtype,0,11) === "image-shift") ? false:true;
	}

	function getImageFFT($imgId) {
		$q = "select "
			."fft.`DEF_id` as fftimageId, "
			."fft.`MRC|image` as fftimage "
			."from "
			."AcquisitionFFTData fft "
			."where "
			."fft.`REF|AcquisitionImageData|source` ='".$imgId."' ";

		$parent = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $parent;
	}

	function getParent($imgId) {
		// Query will have error without these tables
		if (!$this->mysql->isTable('PresetData') || !$this->mysql->isTable('AcquisitionImageTargetData'))
			return NULL;
		$q = " select "
			."parent.`DEF_id` as parentId, "
			."parent.`MRC|image` as parentimage, "
			."pp.`name` as parentpreset, "
			."parenttarget.`type` as parenttype, "
			."parenttarget.`number` as parentnumber, "
			."p.`name` as preset, "
			."a.`DEF_id` as imageId, "
			."a.`MRC|image` as image "
			."from AcquisitionImageData a "
			."left join PresetData p "
			."on (p.DEF_id=a.`REF|PresetData|preset`) "
			."left join AcquisitionImageTargetData parenttarget "
			."on (parenttarget.`DEF_id`=a.`REF|AcquisitionImageTargetData|target`) "
			."left join AcquisitionImageData parent "
			."on (parent.`DEF_id`=parenttarget.`REF|AcquisitionImageData|image`) "
			."left join PresetData pp "
			."on (pp.DEF_id=parent.`REF|PresetData|preset`) "
			."where "
			."a.`DEF_id` ='".$imgId."' ";
		if($Rparent = $this->mysql->getSQLResult($q))
			return $Rparent[0];
		else
			return NULL;
	}

	function getSessionInfoFromImage($imgId) {
		$q = "select s.*, s.`DEF_id` as sessionId "
			."from SessionData s "
			."left join AcquisitionImageData a "
			."on a.`REF|SessionData|session` = s.`DEF_id` "
			."where "
			."a.`DEF_id` ='".$imgId."' ";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $r;
	}

	function getMinimalImageInfo($imgId) {
		//getImageInfo can fail easily.  Add to this one
		//to get minimal Image Info
		//sessionId is needed to get image path and to pass privillage test.
		$q = "select `REF|SessionData|session` as sessionId "
				."from `AcquisitionImageData` "
				."where `DEF_id` = ".$imgId;
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		return $r;
	}

	function getImageInfo($imgId) {
		// --- grid query
		$gridtable = $this->mysql->isTable('GridData');
		$gridselect = ($gridtable) ?
			"grid.`grid ID` as gridId, grid.`insertion`, " : "";
		$gridjoin = ($gridtable) ?
			"left join GridData grid "
			."on (grid.`DEF_id`=a.`REF|GridData|grid`) " : '';
		$cameraemfields = $this->mysql->getFields('CameraEMData');
		$eer_select =	in_array('eer frames', $cameraemfields) ? "c.`eer frames`, ":"";
		// --- check if image has a parent
		$parentinfo = $this->getParent($imgId);
		$parentId = ($parentinfo['parentId'] ?? null) ?: false;
		$parentselect = "";
		$parentjoin = "";
		// get target location on parent, even if fake
		if ($this->mysql->isTable('AcquisitionImageTargetData')) {
			// This query needs to be done even if no parentId for grid atlas display
			$parenttargetfields = $this->mysql->getFields('AcquisitionImageTargetData');
			$parentcoords = "";
			$parentcoords .= (in_array('delta column', $parenttargetfields)) ?
				"parenttarget.`delta column`, " : "";
			$parentcoords .= (in_array('delta row', $parenttargetfields)) ?
				"parenttarget.`delta row`, " : "";
			$parenttargetjoin =
				"left join AcquisitionImageTargetData parenttarget "
				."on (parenttarget.`DEF_id`=a.`REF|AcquisitionImageTargetData|target`) ";
			$parenttargetjoin .= (in_array('REF|CameraEMData|camera', $parenttargetfields)) ?
				"left join CameraEMData cp "
				."on (parenttarget.`REF|CameraEMData|camera`=cp.`DEF_id`) " : "";
		}
		if ($parentId) {
			$parentselect = ""
			."parent.`DEF_id` as parentId, "
			."parent.`MRC|image` as parentimage, "
			."pp.`name` as parentpreset, "
			."parenttarget.`type` as parenttype, "
			."parenttarget.`number` as parentnumber, "
			."floor(parenttarget.`delta column`+cp.`SUBD|dimension|x`/2) as targetx, "
			."floor(parenttarget.`delta row`+cp.`SUBD|dimension|y`/2) as targety, "
			."((c.`SUBD|binning|y`*c.`SUBD|dimension|x`*pi.pixelsize) / "
			."(cp.`SUBD|binning|y`* ppi.pixelsize)) as targetdim, "
			."((c.`SUBD|binning|y`* pi.pixelsize) / "
			."(cp.`SUBD|binning|y`* ppi.pixelsize)) as pixelsizeratio, "
			."((c.`SUBD|binning|y`* sqrt(c.`SUBD|dimension|x`*c.`SUBD|dimension|x` "
			."+ c.`SUBD|dimension|y`*c.`SUBD|dimension|y`) * pi.pixelsize) / "
			."(cp.`SUBD|binning|y`* ppi.pixelsize)) as targetdiam, "
			."(pi.pixelsize/ppi.pixelsize) as pixelsizeratio, "
			."ppi.pixelsize as parentpixelsize, ";
			$parentjoin = ""
			."left join AcquisitionImageData parent "
			."on (parent.`DEF_id`=parenttarget.`REF|AcquisitionImageData|image`) "
			."left join PresetData pp "
			."on (pp.DEF_id=parent.`REF|PresetData|preset`) "
			."left join ScopeEMData pscope on (pscope.`DEF_id`=parent.`REF|ScopeEMData|scope`) "
			."left join SessionData ps1 on (ps1.`DEF_id`=parent.`REF|SessionData|session`) "
			."cross join PixelSizeCalibrationData ppi on "
			."(pscope.`REF|InstrumentData|tem`= ppi.`REF|InstrumentData|tem` and "
			."pscope.magnification = ppi.magnification and "
			."cp.`REF|InstrumentData|ccdcamera` = ppi.`REF|InstrumentData|ccdcamera` "
			."and ppi.`DEF_timestamp` < parent.`DEF_timestamp` ) ";
		}

		$ppselect = ($this->mysql->SQLTableExists('PhasePlateUsageData')) ?
				"a.`REF|PhasePlateUsageData|phase plate` as pp_usageId, " : "";
		// Main query
		$q = "select "
			.$gridselect
			.$parentselect
			.$parentcoords
			."a.`DEF_id` as imageId, "
			."date_format(scope.`DEF_timestamp`, '%Y-%d-%m %T') as `timestamp`,"
			."a.`REF|SessionData|session` as `sessionId`,"
			."a.`MRC|image` as filename, "
			.$ppselect
			."p.`name` as `preset`, "
			."isc.`name` as `scope`, "
			."ic.`name` as `camera`, "
			."c.`SUBD|dimension|x` as dimx, "
			."c.`SUBD|dimension|y` as dimy, "
			."c.`SUBD|binning|y` as binning, "
			."c.`exposure time`, "
			."c.`save frames`, "
			."c.`nframes`, "
			.$eer_select
			."pi.pixelsize as pixelsize, "
			."scope.magnification, "
			."scope.`SUBD|beam tilt|x` as `beam tilt x`, "
			."scope.`SUBD|beam tilt|y` as `beam tilt y`, "
			."scope.`SUBD|image shift|x` as `image shift x`, "
			."scope.`SUBD|image shift|y` as `image shift y`, "
			."scope.`SUBD|stage position|x` as `stage x`, "
			."scope.`SUBD|stage position|y` as `stage y`, "
			."scope.`SUBD|stage position|z` as `stage z`, "
			."scope.`SUBD|stage position|a` as `stage alpha`, "
			."scope.defocus, "
			."scope.`high tension` "
			."from AcquisitionImageData a "
			."left join ScopeEMData scope on (scope.`DEF_id`=a.`REF|ScopeEMData|scope`) "
			."join InstrumentData isc on (isc.`DEF_id`=scope.`REF|InstrumentData|tem`)"
			."left join CameraEMData c on (a.`REF|CameraEMData|camera`=c.`DEF_id`) "
			."join InstrumentData ic on (ic.`DEF_id`=c.`REF|InstrumentData|ccdcamera`)"
			."left join PresetData p on (p.DEF_id=a.`REF|PresetData|preset`) "
			.$parenttargetjoin
			.$gridjoin
			."cross join PixelSizeCalibrationData pi on "
			."(scope.`REF|InstrumentData|tem`= pi.`REF|InstrumentData|tem` and "
			."scope.magnification = pi.magnification and "
			."c.`REF|InstrumentData|ccdcamera`=pi.`REF|InstrumentData|ccdcamera` "
			."and pi.`DEF_timestamp` < a.`DEF_timestamp` ) "
			.$parentjoin
			."where "
			."a.`DEF_id` ='".$imgId."' "
			."order by pi.`DEF_id` desc";
		$Rimageinfo = $this->mysql->SQLQuery($q);
		if ($Rimageinfo === false) return array();
		$imageinfo = mysqli_fetch_array($Rimageinfo,MYSQLI_ASSOC);
		// All diffraction mode instrument should have 'Diffr' as a part of the name
		$imageinfo['is_diffraction'] = (strpos($imageinfo['scope'] ?? '','Diffr')!== false) ? true: false;
		return $imageinfo;
	}

	function getImageBeamTilt($imgid) {
		// Get beam tilt from image shift coma calibration.  Returns 0,0 if
		// no calibration.
		$imginfo = $this->getImageInfo($imgid);
		// image-shift coma is not mag dependent
		$m = $this->getImageMatrixCalibration($imgid, $type='image-shift coma', $mag_depend=false);
		$matrix = matrix($m['a11'],$m['a12'],$m['a21'],$m['a22']);
		$is_x = $imginfo['image shift x'];
		$is_y = $imginfo['image shift y'];
		$vector = array($is_x,$is_y);
		$result_vector = matrix_multiply($matrix, $vector);
		return $result_vector;
	}

	function calcImageBeamTilt($is_x,$is_y,$m) {
		// Calculate beam tilt from image shift coma calibration.  
		// 
		$matrix = matrix($m['a11'],$m['a12'],$m['a21'],$m['a22']);
		$vector = array($is_x,$is_y);
		$result_vector = matrix_multiply($matrix, $vector);
		return $result_vector;
	}

	function getPhasePlateInfo($pp_usageId) {
		if ($this->mysql->isTable('PhasePlateUsageData') && $pp_usageId) {
			$q = "select * from PhasePlateUsageData where `DEF_id`=".$pp_usageId." ";
			$r = ($this->mysql->getSQLResult($q))[0] ?? null;
			return $r;
		}
	}

	function getImageLppFitResults($imageId) {
		if ($this->mysql->isTable('LppFitResultData') && $imageId) {
			$q = "select * from LppFitResultData where `REF|AcquisitionImageData|image`=".$imageId." ";
			$r = $this->mysql->getSQLResult($q);
		} else {
			return array();
		}
		$skipedKeys = ['DEF_timestamp', 'REF|SessionData|session', 'REF|AcquisitionImageData|image'];
		$sharedKeys = ['REF|LppOnNodeRefData|on node ref'];

		$result = [];

		foreach ($r as $subArray) {
			$axisValue = $subArray['axis'];

			// based on Claude code suggestion
			foreach ($subArray as $key => $value) {
				if (in_array($key, $skipedKeys)) {
					continue;
				} elseif ($key === 'DEF_id') {
					$key = 'lpp_fit_id';
				} elseif (in_array($key, $sharedKeys)) {
					// Add shared keys once (no suffix)
					$new_key = str_replace(' ','_',resolveKey($key));
					$result[$new_key] = $value;
				} elseif ($key === 'axis') {
					// Skip the axis key itself or store it if needed
					continue;
				} else {
					// Append axis value as suffix for unique keys
					$new_key = str_replace(' ','_',resolveKey($key));
					$result[$new_key . '_axis' . $axisValue] = $value;
				}
			}
		}
		return $result;
	}

	function getGridId($imgId) {
		if (!$this->mysql->isTable('GridData'))
			return 0;
		$q = "select "
			."grid.`grid ID` as gridId "
			."from AcquisitionImageData a "
			."left join GridData grid "
			."on (grid.`DEF_id`=a.`REF|GridData|grid`) "
			."where "
			."a.`DEF_id` ='".$imgId."' ";

		$Rgridinfo = $this->mysql->SQLQuery($q);
		if ($RfileInfo === false) return '';
		$gridinfo = mysqli_fetch_array($Rgridinfo);
		return $gridinfo['gridId'];
	}

	function getImageRelation($imgId, $preset='', $matchtargetnb=true) {
		if (!$this->mysql->isTable('PresetData') ||!$this->mysql->isTable('AcquisitionImageTargetData')) return array();
		$targetnbwhere = '';
		if ($matchtargetnb) {
			$targetnbwhere = "siblingtarget.`number`= parenttarget.`number` and ";
		}
			$targetnbjoin = "left join AcquisitionImageTargetData siblingtarget "
				."on (siblingtarget.`DEF_id`=sibling.`REF|AcquisitionImageTargetData|target`) ";
		$q = "select "
			."sibling.`DEF_id` as siblingimageId, "
			."sibling.`MRC|image` as siblingimage, "
			."siblingtarget.`type` as siblingtype, "
			."sp.`name` as siblingpreset, "
			."parent.`DEF_id` as parentId, "
			."parent.`MRC|image` as parentimage, "
			."parenttarget.`type` as parenttype, "
			."pp.`name` as parentpreset, "
			."a.`DEF_id` as imageId, "
			."a.`MRC|image` as image, "
			."p.`name` as preset "
			."from "
			."AcquisitionImageData a "
			."left join PresetData p "
			."on (p.DEF_id=a.`REF|PresetData|preset`) "
			."left join AcquisitionImageTargetData parenttarget "
			."on (parenttarget.`DEF_id`=a.`REF|AcquisitionImageTargetData|target`) "
			."left join AcquisitionImageData parent "
			."on (parent.`DEF_id`=parenttarget.`REF|AcquisitionImageData|image`) "
			."left join AcquisitionImageTargetData targets "
			."on (targets.`REF|AcquisitionImageData|image`=parenttarget.`REF|AcquisitionImageData|image`) "
			."left join AcquisitionImageData sibling "
			."on (targets.`DEF_id`=sibling.`REF|AcquisitionImageTargetData|target`) "
			.$targetnbjoin
			."left join PresetData sp on (sp.DEF_id=sibling.`REF|PresetData|preset`) "
			."left join PresetData pp "
			."on (pp.DEF_id=parent.`REF|PresetData|preset`) "
			."where "
			.$targetnbwhere
			."sibling.`MRC|image` <> 'NULL' "
			."and "
			."sibling.`DEF_id` <> a.`DEF_id` ";
			if ($preset)
				$q .= "and siblingtarget.`type`='".$preset."' ";
				#$q .= "and sp.`name`='".$preset."' ";
			$q .="and "
			."a.`DEF_id` ='".$imgId."' ";
		$parents = array();
		$Rparent = $this->mysql->SQLQuery($q);
		while ($parent = mysqli_fetch_array($Rparent, MYSQLI_ASSOC))
			$parents[]=$parent;
		return $parents;
	}


	function getTypeFFT() {
		return $this->ffttypes;
	}

	function findRelation($imgId, $preset, $type='', $matchtargetnb=true) {
		$newimage = array();
		$relations = $this->getImageRelation($imgId, $type, $matchtargetnb);
		foreach ($relations as $relation) {
			$siblingimageId = $relation['siblingimageId'];
			$imagestatus = $this->getViewerImageStatus($siblingimageId);
			if ($relation['siblingpreset']==$preset && $relation['parentId'] && 'hidden' != $imagestatus && 'trash' != $imagestatus ) {
				$newimage['id'] = $siblingimageId;
				$newimage['preset'] = $relation['siblingpreset'];
				break;
			}
		}
		return $newimage;
	}

	function getViewerImageStatus($imgId) {
		if (!$this->mysql->isTable('ViewerImageStatus'))
			return;
        if (!$imgId) return;
		$q = 'select status from ViewerImageStatus '
				.'where `REF|AcquisitionImageData|image` = '.$imgId.' ';
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
        if (!$r) return;
		return $r['status'];
	}

	function findImage($imgId, $preset="") {
	// --- find an image related to an image Id and a preset
		if (!$this->mysql->isTable('PresetData'))
			return array('id'=>$imgId);
		$newimage=array();
		$imageinfo = $this->getImageInfo($imgId);
		if (	empty($preset)
			|| ($imageinfo['preset'] ?? null)==$preset
			|| in_array($preset, $this->defaulttypes)
			|| $preset == $this->manualtype
		) {
			$newimage['id'] = ($imageinfo['imageId'] ?? null) ?: $imgId;
			$newimage['preset'] = ($imageinfo['preset'] ?? null) ?: $preset;
			return $newimage;
		}
		if ($preset == $this->rcttype ) {
			$rctfilename = $this->getRCTfilename($imgId);
			// --- get most recent fields
			$filename = end($this->getFilename($rctfilename,$imageinfo['sessionId']));
			$newimage['id'] = $filename['id'];
			$newimage['preset'] = $imageinfo['preset'];
			return $newimage;
		}

		// --- search for a parent
		$parentId = $imgId;
		while ($parentId) {
			$parent = $this->getParent($parentId);
			$parentId = $parent['parentId'];
			$parentstatus = $this->getViewerImageStatus($parentId);
			$parentpreset=$parent['parentpreset'];
			if ($parentpreset==$preset && $parentstatus !='hidden' && $parentstatus !='trash') {
				$newimage['id'] = $parentId;
				$newimage['preset'] = $parentpreset;
				$newimage['childid'] = $parent['imageId'];
				break;
			}
		}

		// --- search for siblings from a common target
		if (empty($newimage))
			$newimage = $this->findRelation($imgId, $preset);

		// --- search for focus siblings from a different target
		if (empty($newimage))
			$newimage = $this->findRelation($imgId, $preset, 'focus', false);

		return $newimage;

	}

	function getDefocusStats($imgId, $preset) {
		$newimage = $this->findRelation($imgId, $preset, 'focus', false);
		return $newimage;
	}

	function getImageTargets($imgId, $type="acquisition", $tnumber=Null) {
		$tnumber_where = $tnumber ? "t.`number`=".$tnumber." AND ":'';
		$q = " select "
			."floor(t.`delta column`+c.`SUBD|dimension|x`/2) as x, "
			."floor(t.`delta row`+c.`SUBD|dimension|y`/2) as y, "
			."t.`delta column` as `delta column`, "
			."t.`delta row` as `delta row`, "
			."c.`SUBD|dimension|x` as dimx, "
			."c.`SUBD|dimension|y` as dimy, "
			."child.`DEF_id` as childId, "
			."t.`DEF_id` as tId, "
			."t.`version` as tversion, "
			."t.`status` as tstatus, "
			."t.`number` as tnumber, "
			."t.`REF|ImageTargetListData|list` as tlist, "
			."t.`type` as ttype "
			."from AcquisitionImageData as a "
			."left join AcquisitionImageTargetData as t "
			."on (a.`DEF_id` = t.`REF|AcquisitionImageData|image`) "
			."left join CameraEMData c on (t.`REF|CameraEMData|camera`=c.`DEF_id`) "
			."left join AcquisitionImageData as child "
			."on (child.`REF|AcquisitionImageTargetData|target`=t.`DEF_id`) "
			."where "
			."t.`type`='$type' and "
			.$tnumber_where
			."a.`DEF_id`='".$imgId."' "
			."order by `tnumber` ";
		return $this->mysql->getSQLResult($q);
	}

	function getTargetStats($sessionId) {
		$q="SELECT "
		."count(t.DEF_id) as nb, "
		#."lasttarget.DEF_id, `t`.`REF|AcquisitionImageData|image`, "
		."t.status, t.number "
		."FROM ( "
		."SELECT "
		."max(`t`.DEF_id) as DEF_id "
		."FROM `AcquisitionImageTargetData` AS `t` "
		."WHERE `t`.type IN ('acquisition', 'focus') "
		."AND `t`.`REF|SessionData|session`=".$sessionId." "
		#."AND `t`.`REF|AcquisitionImageData|image` = $imageId." "
		."GROUP BY t.`REF|AcquisitionImageData|image`, t.version, t.number "
		." ) lasttarget "
		."LEFT JOIN AcquisitionImageTargetData as t on (t.`DEF_id`=lasttarget.DEF_id) "
		."WHERE 1 "
		."GROUP by t.status ";
		return $this->mysql->getSQLResult($q);
	}

	function matchVersionTargets($targets) {
		$grouptargets = array();
		$ntargets = array();
		if (!is_array($targets))
			return false;

		foreach ($targets as $target)
			$grouptargets[$target['tnumber']][] = $target;

		foreach ($grouptargets as $ts) {
			if (!$this->asChildId($ts)) {
				$ntargets[] = $ts[0];
				continue;
			}
			$this->joinChildId($ts, $ntargets);

		}
		return $ntargets;
	}

	function joinChildId($targets, &$ntargets) {
		foreach ($targets as $target) {

			if (!$target['childId']) {
				$tx = $target['x'];
				$ty = $target['y'];
				continue;
			}

			if ($tx)
				$target['x'] = $tx;
			if ($ty)
				$target['y'] = $ty;

			$ntargets[] = $target;
		}
		return true;
	}

	function asChildId($targets) {
		$ret = false;
		foreach ($targets as $target)
			if ($target['childId']) {
				$ret = true;
				break;
			}
		return $ret;
	}

	function getImageFocusTargets($imgId, $all=false) {
		if (!$all)
			$version = "t.`version`='0' and ";
		$q =	" select "
			."floor(t.`delta column`+c.`SUBD|dimension|x`/2) as x, "
			."floor(t.`delta row`+c.`SUBD|dimension|y`/2) as y, "
			."c.`SUBD|dimension|x` as dimx, "
			."c.`SUBD|dimension|y` as dimy, "
			."t.`DEF_id` as tId, "
			."t.`status` as tstatus, "
			."t.`version` as tversion "
			."from AcquisitionImageData as a "
			."left join AcquisitionImageTargetData as t "
			."on (a.`DEF_id` = t.`REF|AcquisitionImageData|image`) "
			."left join CameraEMData c on (t.`REF|CameraEMData|camera`=c.`DEF_id`) "
			."where (t.`delta row` or t.`delta column`)<>'NULL' and "
			.$version
			."t.`type`='focus' and "
			."a.`DEF_id`='".$imgId."'";
		return $this->mysql->getSQLResult($q);
	}

	function getApplications($name='') {
		$applications = array();
		if ($this->mysql->SQLTableExists("ApplicationData")) {
			$q = "select DEF_Id, name, version from ApplicationData order by name,version";
			$Rapplication = $this->mysql->SQLQuery($q);
			if ($Rapplication === false) return array();
			while($application = mysqli_fetch_array($Rapplication))
				$applications[] = $application;
		}
		return $applications;
	}

	function getAllApplicationIdsOfSameName($id) {
		$app_ids = array();
		$app_info = $this->getApplicationInfo($id);
		$app_name = $app_info['name'];
		$q = "select DEF_id from ApplicationData "
			."where name like '".$app_name."' order by name,version";
		$rapp_ids = $this->mysql->getSQLResult($q);
		foreach ($rapp_ids as $r)
			$app_ids[] = $r['DEF_id'];
		return $app_ids;
	}

	function updateApplicationHideStatus($id,$status) {
		$app_info = $this->getApplicationInfo($id);
		$status_display = $status ? "hidden": "unhidden";
		if ($app_info['hide'] !== $status) {
			$data = array('DEF_timestamp'=>$r[0]['DEF_timestamp'],'hide'=>$status);
			$this->mysql->SQLUpdate('ApplicationData', $data, array('DEF_id'=>$id));
			return $app_info['name']."-".$app_info['version']." is now ".$status_display;
		} else {
			return $app_info['name']." is already ".$status_display;
		}
	}

	function getSQLTableDefinitionXML($table) {

			$crlf = $this->crlf;

			$schema_create = " <sqltable name=\"".$table."\" >$crlf";

			$result = $this->mysql->SQLQuery("SHOW FIELDS FROM $table");
			while($row = mysqli_fetch_array($result))
			{
					$schema_create .= "    <field $crlf";
					$schema_create .= "      name=\"$row[Field]\" $crlf";
					$schema_create .= "      type=\"$row[Type]\" $crlf";

					if(isset($row["Default"]) && (!empty($row["Default"]) || $row["Default"] == "0"))
						$schema_create .= "      default=\"DEFAULT '".$row['Default']."'\" $crlf";
					if($row["Null"] != "YES")
						$schema_create .= "      null=\"NOT NULL\" $crlf";
					if($row["Extra"] != "")
						$schema_create .= "      extra=\"$row[Extra]\" $crlf";
					$schema_create .= "    />$crlf";
			}
			$schema_create = preg_replace("%,".$crlf."$%", "", $schema_create);
			$result = $this->mysql->SQLQuery("SHOW KEYS FROM $table") ;
			while($row = mysqli_fetch_array($result))
			{
					$kname = ($row['Key_name'] == "PRIMARY") ?
				$row['Key_name'] : $this->addBackquotes($row['Key_name']);
					if(($kname != "PRIMARY") && ($row['Non_unique'] == 0))
							$kname="UNIQUE|$kname";
					 if(!isset($index[$kname]))
							 $index[$kname] = array();
						$subpart=($row['Sub_part']) ? '('.$row['Sub_part'].')' : '';
						$index[$kname][] = $this->addBackquotes($row['Column_name']).$subpart;
						$index[$kname]['type'] = $row['Index_type'];
			}

			foreach ($index as $x =>$columns)
			{
	
				if ($type=$columns['type'])
					unset($columns['type']);
				$full = ($type=='FULLTEXT') ? 'FULLTEXT ' : '';
				$schema_create .= "    <key>";
				if($x == "PRIMARY")
					$schema_create .= "PRIMARY KEY (" . implode(", ", $columns) . ")";
				elseif (substr($x,0,6) == "UNIQUE")
					$schema_create .= "UNIQUE ".substr($x,7)." (" . implode(", ",$columns) . ")";
				else
					$schema_create .= $full."KEY ".$x." (" . implode(", ",$columns) . ")";
				$schema_create .= "</key>$crlf";
			}

			$schema_create .= "  </sqltable>$crlf";
			return (stripslashes($schema_create));
	}

	function addBackquotes($field) {
		if (is_array($field)) {
			$formatedfield = array();
			foreach($field as $f)
				$formatedfield[] = '`'.$f.'`';
			return $formatedfield;
		} else {
				return '`'.$field.'`';
		}
	}

	function getXMLData($table, &$buffer, $where="") {
			$add_query = empty($where) ? "" : " WHERE $where";
			$local_query = 'SELECT * FROM ' . $table . $add_query;
			$data = $this->mysql->getSQLResult($local_query);
			$buffer .= $this->array2XML($data,$table);
			return $buffer;
	}

	function array2XML($data, $table) {
		$crlf = $this->crlf;
		$buffer = '  <!-- ' . $table . ' -->' . $crlf;
		foreach($data as $d) {
			$buffer .= '    <sqltable name="' . $table . '" >' . $crlf;
			foreach ($d as $k=>$v) {
				$buffer .= '        <field name="'.$k.'" >'.htmlspecialchars($v)
					.'</field>'.$crlf;
			}
			$buffer .= '    </sqltable>'.$crlf;
		}
		return $buffer;
	}

	function dumpDeleteSession($sessionId) {
			$tables = $this->mysql->getTables();
			// --- Get Reference Ids
			$where = " `DEF_id` = $sessionId ";
			$Rinfo = $this->mysql->SQLQuery("SELECT date_format(DEF_timestamp,'%m/%d/%Y') as date, `name` from SessionData where $where");
			$result = mysqli_fetch_array($Rinfo);
			$name = $result['name'];
			$date = $result['date'];

			$ref_tables[]='SessionData';
			foreach($tables as $table) {
				$result = $this->mysql->SQLQuery("SHOW FIELDS FROM $table");
				if ($result) {
					while($row = mysqli_fetch_array($result))
						if (preg_match("^REF\|SessionData", $row['Field']))
							if(!in_array($table,$ref_tables))
								$ref_tables[]=$table;
				}

			}

			$queries = array();
			foreach($ref_tables as $table) {
		$w = ($table=="SessionData") ? $where : " `REF|SessionData|session` = $sessionId ";
		$q = "select count(DEF_id) as nb from `$table` where $w ";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		$nb = $r['nb'];
		if ($nb) {
			// $q = "delete from `$table` where $w ";
			$q = "$nb from $table ";
			echo $q;
			echo "<br>";
			$queries[] = $q;
		}
			}

			// $this->mysql->SQLQueries($queries);
	}

	function dumpDefaultTables($tables) {
		$crlf = $this->crlf;
		$dump =  '<!--' . $crlf
			.  '-' . $crlf
			.  '- Default Table XML-Dump' . $crlf
			.  '- http://emg.nysbc.org/ ' . $crlf
			.  '-' . $crlf
			.  '- Tables: ' . $crlf;

		$definition=$content='';
		foreach($tables as $table) {
			$value=false;
			if (is_array($table)) {
				$table=$table[0];
				$value=$table[1];
			}
			if (!$this->mysql->SQLTableExists($table))
				continue;
			$definition .= $this->getSQLTableDefinitionXML($table);
			if ($value) {
				$this->getXMLData($table, $content);
			}
			$dump .=  '-	'.$table. $crlf;
		}

		$dump .=   '-' . $crlf
			.  '-->' . $crlf . $crlf
			.  '<defaulttables>' . $crlf;
		$this->buildXML($definition, $content, $dump);
		$dump .= "</defaulttables>" . $crlf;
		return $dump;
	}

	function dumpCalibrations($tables, $scopeId, $cameraId, $limit, $types=array()) {
		$crlf = $this->crlf;
		list($scopeinfo) = $this->getInstrumentInfo($scopeId);
		list($camerainfo) = $this->getInstrumentInfo($cameraId);
		$dump =  '<!--' . $crlf
			.  '-' . $crlf
			.  '- Calibrations XML-Dump' . $crlf
			.  '- http://emg.nysbc.org/ ' . $crlf
			.  '-' . $crlf
			.  '- Scope:' . $scopeinfo['name'].$crlf
			.  '- Camera:' . $camerainfo['name']. $crlf
			.  '- Date : ' . date("F j, Y, g:i a").$crlf
			.  '-' . $crlf
			.  '- Calibrations: ' . $crlf;

		foreach($tables as $table) {
			if (!$this->mysql->SQLTableExists($table))
				continue;
			$table_fields = $this->mysql->getFields($table);
			if (in_array('type', $table_fields) && $types) {
				$rall = array();
				foreach ($types as $type) {
					$r = $this->getCalibrations($table, $scopeId, $cameraId, $limit, $type);
					if (!$r[0]['type'])
						continue;
					$rall = array_merge($rall, $r);
					$dump .=  '-		'.$type. $crlf;
				}
				$content .= $this->array2XML($rall, $table);
			} else {
				$r = $this->getCalibrations($table, $scopeId, $cameraId, $limit);
				$content .= $this->array2XML($r, $table);
			}
			$definition .= $this->getSQLTableDefinitionXML($table);
			$dump .=  '-	'.$table. $crlf;
		}
		$dump .=   '-' . $crlf
			.  '-->' . $crlf . $crlf
			.  '<calibrationdump>' . $crlf;
		$this->buildXML($definition, $content, $dump);
		$dump .= "</calibrationdump>" . $crlf;
		return $dump;
	}

	function getApplicationInfo($id) {
		list($r) = $this->getDataInfo('ApplicationData', $id);
		return $r;
	}

	function dumpApplicationData($applicationId, $format="xml") {
			$crlf = $this->crlf;
			$tbl_applicationdata="ApplicationData";
			$result = $this->mysql->SQLQuery("SHOW TABLES");
			if (!$result) return;
			while($row = mysqli_fetch_row($result))
		$tables[] = $row[0];
			// --- Get Reference Ids
			$where = " `DEF_Id` = $applicationId ";
			$Rinfo = $this->mysql->SQLQuery("SELECT date_format(DEF_timestamp,'%m/%d/%Y') as date, `name`, `version` from $tbl_applicationdata where $where");
			$result = mysqli_fetch_array($Rinfo);
			$name = $result['name'];
			$version = $result['version'];
			$date = $result['date'];

			$ref_tables=array();
			foreach($tables as $table) {
		if ($table=="LaunchedApplicationData" || $table=="launchedapplicationdata")
			continue;
				$result = $this->mysql->SQLQuery("SHOW FIELDS FROM $table");
				while($row = mysqli_fetch_array($result))
			if (preg_match("%^REF\|$tbl_applicationdata%", $row['Field']))
				if(!in_array($table,$ref_tables))
					$ref_tables[]=$table;
			}

			if ($format=="sql") {
		$getdefinition="mysql->getSQLTableDefinition";
		$getdata="mysql->getSQLTableContent";
		$dump      =  '# Leginon Application-SQL-Dump' . $crlf
                           .  '# http://emg.nysbc.org/ ' . $crlf
                           .  '#' . $crlf
                           .  '# Application : ' . $name . $crlf
                           .  '# Version     : ' . $version . $crlf
                           .  '# Date : ' . $date . $crlf
                           .  '#' . $crlf . $crlf;

			} else if ($format="xml") {
		$getdefinition="getSQLTableDefinitionXML";
		$getdata="getXMLData";
		$dump =  '<!--' . $crlf
                             .  '-' . $crlf
                             .  '- Application XML-Dump' . $crlf
                             .  '- http://emg.nysbc.org/ ' . $crlf
                             .  '-' . $crlf
                             .  '- Application :' . $name . $crlf
                             .  '- Version     :' . $version . $crlf
                             .  '- Date : ' . $date . $crlf
                             .  '-' . $crlf
                             .  '-->' . $crlf . $crlf
                             .  '<applicationdump>' . $crlf;
			}

			eval('$table_def='.'$this->'.$getdefinition.'($tbl_applicationdata);');
			foreach($ref_tables as $table) {
				eval('$table_def.='.'$this->'.$getdefinition.'($table);');
			}



			eval('$this->'.$getdata.'($tbl_applicationdata, $buffer, $where);');

			$where = " `REF|ApplicationData|application` = $applicationId";
			foreach($ref_tables as $table) {
				eval('$this->'.$getdata.'($table, $buffer, $where);');
		}

			if($format=="xml") {
				$this->buildXML($table_def, $buffer, $dump);
		$dump .= "</applicationdump>" . $crlf;
			} else {
		$dump .= $table_def;
		$dump .= $buffer;
			}

		return $dump;

	}

	function download($filename, $content) {

		$mime_type = (USR_BROWSER_AGENT == 'MSIE' || USR_BROWSER_AGENT == 'OPERA')
		? 'application/octetstream'
		: 'application/octet-stream';

		$now = gmdate('D, d M Y H:i:s') . ' GMT';

		header('Content-Type: ' . $mime_type);
		header('Expires: ' . $now);
		if (USR_BROWSER_AGENT == 'MSIE') {
			header('Content-Disposition: inline; filename="' . $filename . '"');
			header('Cache-Control: must-revalidate, post-check=0, pre-check=0');
			header('Pragma: public');
		} else {
			header('Content-Disposition: attachment; filename="' . $filename . '"');
			header('Pragma: no-cache');
		}
		echo $content;

	}

	function getEngine() {
		return (defined('DB_ENGINE')) ? DB_ENGINE: '';
	}
	function importTables($filename) {
		$app = new XMLApplicationImport($filename);
		$sqldef = $app->getSQLDefinitionQueries();
		$sqldata = $app->getSQLDataQueries();
		$fieldtypes = $app->getFieldTypes();
		$engine = $this->getEngine();
		if ($this->mysql->checkDBConnection()) {
			$this->mysql->SQLAlterTables($sqldef, $fieldtypes, $engine);
			foreach ((array)$sqldata as $table=>$queries) {
				foreach($queries as $query) {
					eval("\$sqlinsert= \"".addslashes($query)."\";");
						$this->mysql->SQLQuery($sqlinsert,true);
				}
			}
		}
			return true;
	}

	function getGroupInfo($name){
		$q = "select name, `REF|projectdata|privileges|privilege`
				from GroupData where name = $name";

		$groupInfo = $this->mysql->SQLQuery($q, true);
		if (!$groupInfo){
			return false;
		}
		return $groupInfo;
	}

	function addGroupInfo($name, $description, $privilege){
		$q = "insert into GroupData(name, description, `REF|projectdata|privileges|privilege`)
				valuses('$name', '$description', $privilege)";

		$result = $this->mysql->SQLQuery($q, true);

		if(!$result)
			return false;
		return true;
	}

	function importCalibrations($xmldata, $scopeId, $cameraId) {
		if (!$scopeId && !$cameraId) {
			echo "no instrument found";
			return false;
		}
		$app = new XMLCalibrationImport($xmldata);
		$sqldef = $app->getSQLDefinitionQueries();
		$sqldata = $app->getSQLDataQueries();
		$fieldtypes = $app->getFieldTypes();
		$fieldvalues = $app->getFieldValues();
		if ($changes=$this->mysql->SQLAlterTables($sqldef, $fieldtypes))
			echo "<br>".$changes;

		//--- insert a SessionData to link InstrumentData w/ Calibrations
		$q = "insert into `SessionData` (`name` ) "
			. " VALUES "
			. " ( concat('importcal', DATE_FORMAT(now(), '%Y%m%d%H%i%s')) ) ";

		$sessionId = $this->mysql->SQLQuery($q, True);
		if (!$sessionId) {
			echo "no session table";
			return false;
		}

		//--- insert new Calibrations data;
		if (is_array($sqldata))
		foreach ($sqldata as $table=>$queries) {
			foreach($queries as $query) {
				eval("\$sqlinsert= \"".addslashes($query)."\";");
					$this->mysql->SQLQuery($sqlinsert,true);
			}
		}
		return true;
	}

	function importApplication($data) {
		$app = new XMLApplicationImport($data);
		$sqldef = $app->getSQLDefinitionQueries();
		$sqldata = $app->getSQLDataQueries();
		$fieldtypes = $app->getFieldTypes();
		$fieldvalues = $app->getFieldValues();
		$this->sqldefinitions = $sqldef;
		$this->sqlfieldtypes = $fieldtypes;
		$this->sqlfieldvalues = $fieldvalues;
		//--- Generate the tables
		$this->mysql->SQLQueries($sqldef);
		//--- Check if application exits
		$applicationinfo = $fieldvalues['ApplicationData'];
		foreach($applicationinfo as $k=>$v) {
			if (preg_match('%DEF_%',$k) || preg_match('%version%',$k) || preg_match('%hide%',$k)) continue;
			$sqlwhere[] = "`$k`=$v";
		}
		$where = implode(" AND ", $sqlwhere);
		$query = "Select `DEF_id`, name, version from ApplicationData where $where ";
		$query .= "order by `version` desc ";
		$Rresult = $this->mysql->SQLQuery($query);
		$result = mysqli_fetch_array($Rresult);
		$appinsert = $sqldata['ApplicationData'][0];
		if ($result) {
			//--- This makes the new import always the highest local version
			$newversion = $result['version']+1;
		} else {
			$newversion = 0;
		}
		$applicationinfo['version'] = $newversion;
		$appinsert = $this->modifyApplicationDataInsert($appinsert,'version',$newversion);
		//always not hidden
		$appinsert = $this->modifyApplicationDataInsert($appinsert,'hide',0);
		$sqldata['ApplicationData'][0] = $appinsert;
		//--- insert new ApplicationData data;
		foreach ($sqldata as $table=>$queries) {
			foreach($queries as $query) {
				if ($table=="ApplicationData")
					$applicationId = $this->mysql->SQLQuery($queries[0], true);
				else {
					eval("\$sqlinsert= \"".addslashes($query)."\";");
					$this->mysql->SQLQuery($sqlinsert,true);
				}
			}
		}

		$msg = "Application "
			.str_replace('"', '', $applicationinfo['name'])
			."-"
			.str_replace('"', '', $applicationinfo['version'])
			." imported successfully"
			." on ".$this->mysql->getSQLHost();
		return $msg;
	}

	function modifyApplicationDataInsert($sqldata,$key,$value) {
		$key_value = explode('VALUES',$sqldata);
		$keys = explode(',',$key_value[0]);
		$count = count($keys);
		$i = 0;
		foreach ($keys as $k) {
			$pos = strpos($k,$key);
			if ($pos) break;
			$i += 1;
		}
		$values = explode(',',$key_value[1]);
		if ($i == 0) {
			$oldvalue = substr($values[$i],1);
			$newvalue = '('.$value;
		} elseif ($i == $count - 1) {
			$oldvalue = substr($values[$i],0,-2);
			$newvalue = $value.') ;';
		} else {
			$oldvalue = $values[$i];
			$newvalue = $value;
		}
		$values[$i] = $newvalue;
		$key_value = array($key_value[0],implode(',',$values));
		$newsqldata = implode('VALUES',$key_value);
		return $newsqldata;
	}
	function importInfo() {
		return array(	"Definition"=>$this->sqldefinitions,
				"FieldTypes"=>$this->sqlfieldtypes,
				"FieldValues"=>$this->sqlfieldvalues
			);
	}

	function buildXML($definition, $content, &$dump) {
		 $crlf = $this->crlf;
		 $dump .= " <definition>" . $crlf
		 	 . $definition . $crlf
		 	 . " </definition>" . $crlf
		 	 . " <data>" . $crlf
		 	 . $content . $crlf
		 	 . " </data>" . $crlf;
	}

	function handler($value) {
		echo "$value;$this->crlf";
	}

	function getAllGoniometerModels() {
		$models=array();
		$q="SELECT `DEF_id`, concat(date_format(DEF_timestamp,'%d-%b-%Y'), label, axis) as label from StageModelCalibrationData order by `DEF_timestamp` DESC";
		$q="SELECT `DEF_id`, concat(label,' ',axis) as label  from StageModelCalibrationData order by `DEF_timestamp` DESC";
		$result = $this->mysql->SQLQuery($q);
		if($result != false){
			while ($row= mysqli_fetch_array($result, MYSQLI_ASSOC))
				$models[] = $row;
		}
		return $models;
	}

	function getGoniometerModelsByHost($hostname) {
		$models=array();

		$q="SELECT s.`DEF_id`, concat(s.label,' ',s.axis) as label "
		." from StageModelCalibrationData s "
		." left join InstrumentData t on s.`REF|InstrumentData|tem` = t.`DEF_id` "
		." left join InstrumentData c on s.`REF|InstrumentData|ccdcamera` = c.`DEF_id` "
		." where t.`hostname` = '$hostname' "
		." order by s.`DEF_timestamp` DESC";
		$result = $this->mysql->SQLQuery($q);
		if($result != false){
			while ($row= mysqli_fetch_array($result, MYSQLI_ASSOC))
				$models[] = $row;
		}
		return $models;
	}

	function getGoniometerModelId($label, $axis) {
		$q="SELECT `DEF_id` from StageModelCalibrationData where label=\"$label\" and axis=\"$axis\" order by `DEF_timestamp` DESC limit 1";
		$result = $this->mysql->SQLQuery($q);
		$row = mysqli_fetch_array($result);
		return $row['DEF_id'];
	}

	function getGoniometerModel($Id) {
		$q="SELECT * from StageModelCalibrationData where `DEF_id` = \"$Id\"";
		$result = $this->mysql->SQLQuery($q);
		$row = mysqli_fetch_array($result, MYSQLI_ASSOC);
		return $row;
	}

	function getDriftTime($imageId) {
		$ids = array();
		if (is_array($imageId)) {
			foreach ($imageId as $id) {
				$ids[] = 't.`REF|AcquisitionImageData|image`='.$id;
			}
		} else {
			$ids[] = 't.`REF|AcquisitionImageData|image`='.$imageId;
		}
		$sqlwhere = '('.implode(' OR ', $ids).')';
		$q="select  "
		."t.`REF|AcquisitionImageData|image` as imageId, "
		."t.`DEF_id` as targetId, "
		."t.`version` as `target version`, "
		."sum(time_to_sec((DATE_SUB(d2.`DEF_timestamp`, INTERVAL "
		."date_format(d1.`DEF_timestamp`, '%T') HOUR_SECOND)))) as `total` "
		."from (DriftData d1 , DriftData d2) "
		."left join AcquisitionImageTargetData as t  "
		."on (t.`DEF_id` = d1.`REF|AcquisitionImageTargetData|target`)  "
		."where "
		."d2.`DEF_id`=d1.`DEF_id`+1 and "
		."d2.`REF|AcquisitionImageTargetData|target` = d1.`REF|AcquisitionImageTargetData|target` and "
		.$sqlwhere." and  "
		."t.`type`='focus'   "
		."group by t.`REF|AcquisitionImageData|image` ";
		return $this->mysql->getSQLResult($q);
	}

	function getDriftedImages($id) {
		return $this->getDriftData($id, 'session', true);
	}

	function getDriftDataFromSessionId($id) {
		$binnedpixelsize = $this->getDriftMeasurementPixelSizeFromSession($id);
		// return in pixels in case that the query fail (might happen to
		//very old data)
		If (!$binnedpixelsize) {
			$binnedpixelsize = 1;
			$unit = 'Pixels';
		} else {
			$unit = 'Meters';
		}
		$driftdata = $this->getDriftData($id, 'session');
		if (!is_array($driftdata) || empty($driftdata)) return $driftdata;

		$scaleddriftdata = array();
		foreach ($driftdata as $drift) {
			$drift['driftx'] = $drift['driftx'] * $binnedpixelsize;
			$drift['drifty'] = $drift['drifty'] * $binnedpixelsize;
			$drift['driftvalue'] = $drift['driftvalue'] * $binnedpixelsize;
			$drift['rate'] = $drift['rate'] * $binnedpixelsize;
			$scaleddriftdata[] = $drift;
		}
		return array($scaleddriftdata, $unit);
	}

	function getDriftDataFromImageId($id) {
		return $this->getDriftData($id, 'image');
	}

	function getDriftData($id, $type, $group=false) {
		switch ($type) {
			case 'image':
				$condition = "`t`.`REF|AcquisitionImageData|image`='$id' and  ";
				break;
			case 'session':
				$condition = "`t`.`REF|SessionData|session` = '$id' and ";
				break;
		}

		$select =  "UNIX_TIMESTAMP(d1.`DEF_timestamp`) as `unix_timestamp`, "
		."date_format(d1.`DEF_timestamp`, '%Y-%d-%m %T') as `timestamp`, "
		."a.`MRC|image` as filename, "
		."t.`REF|AcquisitionImageData|image` as imageId, "
		."t.`DEF_id` as targetId, "
		."d1.cols as driftx, "
		."d1.`rows` as drifty, "
		."@val:=sqrt(d1.`rows`*d1.`rows` + d1.`cols`*d1.`cols`) as driftvalue, "
		."d1.interval as `interval`, "
		."@val/d1.interval as `rate` ";

		$sqlgroup = '';
		if ($group) {
			$select = "UNIX_TIMESTAMP(d1.`DEF_timestamp`) as `timestamp`, "
			."t.`REF|AcquisitionImageData|image` as imageId, "
			."t.`DEF_id` as targetId, "
			."count(t.`DEF_id`) as nb_targetId ";
			$sqlgroup = "group by t.`REF|AcquisitionImageData|image`  having nb_targetId > 1 ";
		}

		$q="select  "
		.$select
		."from DriftData d1 "
		."left join AcquisitionImageTargetData as t  "
		."on (t.`DEF_id` = d1.`REF|AcquisitionImageTargetData|target`)  "
		."left join AcquisitionImageData as a on (a.`DEF_id` = t.`REF|AcquisitionImageData|image`) "
		."where "
		.$condition
		." 1 "
//		."t.`type`='focus' "
		.$sqlgroup;
		return $this->mysql->getSQLResult($q);
	}

	function getDriftMeasurementPixelSizeFromSession($id) {
		$q = 'select '
			.' pi.pixelsize, p.`SUBD|binning|x` as binning '
			.'from (DriftMonitorRequestData d , PixelSizeCalibrationData pi) '
			.'left join PresetData p on d.`presetname` = p.`name` '
			.'where (p.`REF|InstrumentData|tem`=pi.`REF|InstrumentData|tem` '
			.'	and p.magnification = pi.magnification '
			.'	and p.`REF|InstrumentData|ccdcamera`=pi.`REF|InstrumentData|ccdcamera` '
			.'	and pi.`DEF_timestamp` < d.`DEF_timestamp` ) '
			.'	and d.`REF|SessionData|session` = '.$id.' '
			.'	and p.`REF|SessionData|session` = '.$id.' '
			.'order by pi.`DEF_timestamp` desc limit 1 '
			;
		$preset = ($this->mysql->getSQLResult($q))[0] ?? null;
		// no calibration found: caller falls back to pixels
		if (!$preset) return 0;

		return $preset['pixelsize'] * $preset['binning'];
	}

	function getFocusResultData($id, $correction_type, $method, $status='ok') {

		switch ($correction_type) {
			case 'both':
				$condition1 = "  ";
				break;
			case 'Stage Z':
				$condition1 = "`f`.`defocus correction` = '".$correction_type."' and ";
				break;
			case 'defocus':
				$condition1 = "`f`.`defocus correction` = '".$correction_type."' and ";
				break;
		}

		switch ($method) {
			case 'Stage Tilt':
				$condition2 = " `f`.`method` = '".$method."' and ";
				break;
			case 'bad':
				$condition2 = " `f`.`method` = '".$method."' and ";
				break;
			case 'all':
				$condition2 = " ";
				break;
		}

		switch ($status) {
			case 'ok':
				$condition3 = " `f`.`status` = '".$status."' and ";
				break;
			case 'bad':
				$condition3 = " `f`.`status` like '%fit untrusted%' and ";
				break;
			case 'all':
				$condition3 = " ";
				break;
		}

		$select =  "UNIX_TIMESTAMP(f.`DEF_timestamp`) as `unix_timestamp`, "
		."date_format(f.`DEF_timestamp`, '%Y-%d-%m %T') as `timestamp`, "
		."a.`MRC|image` as filename, "
		."t.`REF|AcquisitionImageData|image` as imageId, "
		."t.`DEF_id` as targetId, "
		."f.defocus, "
		."f.`stigx`, "
		."f.`stigy`, "
		."f.`min` as fit_residual, "
		."f.status, "
		."f.`DEF_id` as foc_resultId, "
		."f.method ";

		$q="select  "
		.$select
		."from FocuserResultData as f "
		."left join AcquisitionImageTargetData as t  "
		."on (t.`DEF_id` = f.`REF|AcquisitionImageTargetData|target`)  "
		."left join AcquisitionImageData as a on (a.`DEF_id` = t.`REF|AcquisitionImageData|image`) "
		."where "
		.$condition1
		.$condition2
		.$condition3
		." f.`REF|SessionData|session`=".$id." "
		." ";
		return $this->mysql->getSQLResult($q);
	}

	function getMeasurements($label, $axis, $ModelId) {
		$q = " select m.$axis,
			 sm.mean/(delta/SQRT(m.imagex*m.imagex +  m.imagey*m.imagey)) as norm
			from StageMeasurementData m
			left join StageModelMagCalibrationData sm
			on (sm.axis=m.axis and sm.label = m.label and sm.magnification = m.magnification)
			left join StageModelCalibrationData s
			on (s.axis=sm.axis and s.label = sm.label)
			where m.label='$label' and m.axis='$axis' and s.`DEF_id`='$ModelId'
			and (s.`DEF_timestamp`<= sm.`DEF_timestamp`+120 and s.`DEF_timestamp`>= sm.`DEF_timestamp`-120)";
		return $this->mysql->getSQLResult($q);
	}

	function getRelatedIceThicknessFromSession($sessionId, $preset) {
		$q="SELECT "
		."`a`.`MRC|image` as `image`, "
		."`a`.`DEF_id` as imageId, "
		."`hstats`.`mean`, `hstats`.`thickness-mean`, `hstats`.`stdev`, "
		."parent.`MRC|image` as `parent_image`, "
		."`parent`.`DEF_id` as parentId, "
		."`hstatsp`.`mean` as `parent_mean`, `hstatsp`.`thickness-mean` as `parent_thickness-mean`, `hstatsp`.`stdev` as `parent_stdev` "
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `AcquisitionImageTargetData` AS `target` "
		."ON (`target`.DEF_id = `a`.`REF|AcquisitionImageTargetData|target`) "
		."LEFT JOIN `AcquisitionImageData` AS `parent` "
		."ON (`parent`.`DEF_id`=`target`.`REF|AcquisitionImageData|image`) "
		."LEFT JOIN `HoleFinderPrefsData` AS `h` "
		."ON (`a`.`DEF_id`=`h`.`REF|AcquisitionImageData|image`) "
		."LEFT JOIN `HoleStatsData` AS `hstats` "
		."ON (`h`.`DEF_id`=`hstats`.`REF|HoleFinderPrefsData|prefs`) "
		."LEFT JOIN `HoleFinderPrefsData` AS `hp` "
		."ON (`parent`.`DEF_id`=`hp`.`REF|AcquisitionImageData|image`) "
		."LEFT JOIN `HoleStatsData` AS `hstatsp` "
		."ON (`hp`.`DEF_id`=`hstatsp`.`REF|HoleFinderPrefsData|prefs`) "
		."LEFT JOIN `AcquisitionImageTargetData` AS `target_parent` "
		."ON (`parent`.`DEF_id`=`target_parent`.`REF|AcquisitionImageData|image` AND `target_parent`.`number`=`target`.`number` AND `target_parent`.`status`='done') "
		."left join CameraEMData cpp "
		."on (target_parent.`REF|CameraEMData|camera`=cpp.`DEF_id`) "
		."LEFT JOIN `PresetData` AS `p` "
		."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."WHERE "
		."`a`.`REF|SessionData|session` = '$sessionId' "
		."AND `p`.`name` ='".$preset."' "
		."AND `hstats`.`mean` IS NOT NULL "
		."AND ABS(floor(target_parent.`delta column`+cpp.`SUBD|dimension|x`/2)-`hstatsp`.`column`) < 2 "
		."AND ABS(floor(target_parent.`delta row`+cpp.`SUBD|dimension|y`/2)-`hstatsp`.`row`) < 2 "
		."group by a.DEF_id";
		return $this->mysql->getSQLResult($q);
	}

	function _getFinderPrefsArray() {
		$r = array(array('table'=>'HoleFinderPrefsData','ref'=>'prefs'));
		if ($this->mysql->isTable('ScoreTargetFinderPrefsData')) {
			$r[] = array('table'=>'ScoreTargetFinderPrefsData','ref'=>'score-prefs');
		}
		return $r;
	}
	function getIceThicknessFromImage($imageId) {
		$prefs = $this->_getFinderPrefsArray();
		$all = array();
		foreach ($prefs as $v) {
			$r=$this->_getIceThicknessFromImage($imageId, $v);
			$all = array_merge($all,$r);
		}
		return $all;
	}

	function _getIceThicknessFromImage($imageId, $pref) {
		$preftable = $pref['table'];
		$ref = $pref['ref'];
		$q="SELECT DISTINCT"
			."`h`.`DEF_id`, `h`.`DEF_timestamp`, "
			."`h`.`stats-radius`, `h`.`edge-threshold`, "
			."`h`.`REF|AcquisitionImageData|image`, `h`.`ice-zero-thickness`, "
			."`h`.`edge-lpf-size`, `h`.`threshold-value`, "
			."`h`.`edge-filter-type`, `h`.`lattice-tolerance`, "
			."`h`.`ice-min-thickness`, `h`.`lattice-spacing`, "
			."`h`.`ice-max-stdev`, `h`.`ice-max-thickness`, "
			."`hstats`.`column`, `hstats`.`stdev`, "
			."`hstats`.`mean`, `hstats`.`thickness-mean`, "
			."`hstats`.`REF|".$preftable."|".$ref."`, `hstats`.`row` "
			."FROM "
			."`".$preftable."` AS `h` "
			."LEFT JOIN `HoleStatsData` AS `hstats` "
			."ON (`h`.`DEF_id`=`hstats`.`REF|".$preftable."|".$ref."`) "
			."LEFT JOIN `AcquisitionImageData` AS `a` "
			."ON (`a`.`DEF_id`=`h`.`REF|AcquisitionImageData|image`) "
			."WHERE "
			."`h`.`REF|AcquisitionImageData|image` = '$imageId' ";
		return $this->mysql->getSQLResult($q);
	}

	function getFrameSavedPresets($sessionId) {
		$q="SELECT DISTINCT"
			."`p`.`name`, `a`.`REF|SessionData|session` "
			."FROM "
			."`AcquisitionImageData` AS `a` "
			."LEFT JOIN `PresetData` AS `p` "
			."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
			."WHERE "
			."a.`REF|SessionData|session` = '$sessionId' "
			."AND p.`save frames` = 1 ";
		return $this->mysql->getSQLResult($q);
	}

	function getIceThicknessPresets($sessionId) {
		$prefs = $this->_getFinderPrefsArray();
		$all = array();
		foreach ($prefs as $v) {
			$r=$this->_getIceThicknessPresets($sessionId, $v);
			$all = array_merge($all,$r);
		}
		return $all;
	}

	function _getIceThicknessPresets($sessionId, $pref) {
		$preftable = $pref['table'];
		$ref = $pref['ref'];
		$q="SELECT DISTINCT"
			."`p`.`name`, `h`.`REF|SessionData|session` "
			."FROM "
			."`".$preftable."` AS `h` "
			."LEFT JOIN `AcquisitionImageData` AS `a` "
			."ON (`a`.`DEF_id`=`h`.`REF|AcquisitionImageData|image`) "
			."LEFT JOIN `PresetData` AS `p` "
			."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
			."WHERE "
			."a.`REF|SessionData|session` = '$sessionId' ";
		return $this->mysql->getSQLResult($q);
	}

	function getImageStats($sessionId="", $preset="") {
		$where = array();
		$sqlwhere = '';
		$preselect = '';
		$prejoin = '';

		if ($sessionId) {
			$where[] = "`a`.`REF|SessionData|session` = $sessionId";
		}

		if ($preset) {
			$preselect = ", `p`.`name`, `p`.`magnification`";
			$prejoin = "LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`)";
			$where[] = "`p`.`name` = '$preset'";
		}

		if ($where)
			$sqlwhere = "WHERE ".implode(' AND ', $where);


		$q="SELECT "
		."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) as `unix_timestamp` , "
		."`a`.`DEF_timestamp` as `timestamp` , "
		."CONCAT(`a`.`filename`,'.mrc') AS filename, "
		."`s`.`min`, `s`.`max`, "
		."`s`.`REF|AcquisitionImageData|image` as `imageId`, "
		."`s`.`REF|AcquisitionImageData|image` as `image_id`, "
		."`s`.`stdev`, `s`.`mean` "
		.$preselect
		."FROM "
		."`AcquisitionImageStatsData` AS `s` "
		."LEFT JOIN `AcquisitionImageData` AS `a` "
		."ON (`a`.`DEF_id`=`s`.`REF|AcquisitionImageData|image`) "
		.$prejoin
		.$sqlwhere ;
		return $this->mysql->getSQLResult($q);
	}

	function getSiblingsFromPreset($sessionId, $preset="") {
		if($preset) {
			$sqlpreset="AND `p`.name='$preset' ";
		}
		$q="select a.`DEF_id` as id FROM"
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `PresetData` AS `p` "
		."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."WHERE `a`.`REF|SessionData|session`=$sessionId "
		.$sqlpreset." limit 1";
		$r = ($this->mysql->getSQLResult($q))[0] ?? null;
		$imageId = $r['id'];
		return $this->getSiblings($imageId);
	}

	function getSiblings($imageId) {
		$sqlwhere="WHERE a.`DEF_id`=$imageId";
		$q="SELECT "
		."`a`.`DEF_id` as a_id, "
		."`p`.`DEF_id` as a_presetId, "
		."`p`.`name` as a_preset, "
		."`sibling`.`DEF_id` as s_id, "
		."`s_p`.`DEF_id` as s_presetId, "
		."`s_p`.`name` as s_preset "
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `PresetData` AS `p` "
		."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."LEFT JOIN `AcquisitionImageTargetData` AS `t` "
		."ON (`t`.`DEF_id`=`a`.`REF|AcquisitionImageTargetData|target`) "
		."LEFT JOIN AcquisitionImageData AS `sibling` "
		."ON (`sibling`.`REF|AcquisitionImageTargetData|target`=`t`.`DEF_id`) "
		."LEFT JOIN `PresetData` AS `s_p` "
		."ON (`s_p`.`DEF_id`=`sibling`.`REF|PresetData|preset`) "
		.$sqlwhere ;
		return $this->mysql->getSQLResult($q);
	}

	function getDefocus($sessionId, $preset="", $stats=false) {
		$wherepreset=($preset) ? "AND `p`.name='$preset'" : "";
		$q="SELECT "
		."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) AS `unix_timestamp`, "
		."`a`.`DEF_timestamp` AS `timestamp`, "
		."`p`.`name`, "
		."`s`.`defocus` "
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `PresetData` AS `p` "
		."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."LEFT JOIN `ScopeEMData` AS `s` "
		."ON (`s`.`DEF_id`=`a`.`REF|ScopeEMData|scope`) "
		."WHERE "
		."`a`.`REF|SessionData|session`=$sessionId "
		.$wherepreset;
		if ($stats) {
			return $this->getStats("defocus", $q);
		}
		return $this->mysql->getSQLResult($q);
	}

	function getImageShiftPresets($sessionId) {
		$q="SELECT count(*) as count, "
			."`p`.`name`, "
			."`p`.`magnification` "
			."FROM `AcquisitionImageData` AS `a` "
			."LEFT JOIN `PresetData` AS `p` "
			."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
			."LEFT JOIN `ScopeEMData` AS `s` "
			."ON (`s`.`DEF_id`=`a`.`REF|ScopeEMData|scope`) "
			."WHERE "
			."`a`.`REF|SessionData|session`=$sessionId "
			."GROUP BY `p`.`name` ";
		$results = $this->mysql->getSQLResult($q);
		$defaultname = 'en';
		$maxcount = 0;
		foreach ($results as $r) {
			if ($maxcount < $r['count']) {
				$maxcount = $r['count'];
				$defaultname = $r['name'];
			}
		}
		$q="SELECT DISTINCT"
			."`a`.`SEQ|preset order` as presets "
			."FROM "
			."`AcquisitionSettingsData` AS `a` "
			."LEFT JOIN `SessionData` AS s "
			."ON a.`REF|SessionData|session` = s.`DEF_id` "
			."WHERE "
			."a.`REF|SessionData|session` = '$sessionId' "
			."AND a.`move type` = 'image shift' ";
		$results = $this->mysql->getSQLResult($q);
		$presetnames = array();
		if (empty($results)) {
			$presults[] = array('name'=>$defaultname,'REF|SessionData|session'=>$sessionId);
		} else {
			foreach ($results as $r) {
				$presetseq = $r['presets'];
				$presets = substr($presetseq,1,-1);
				$presetarray = explode(',',$presets);
				foreach ($presetarray as $preset) {
					$clean_preset = trim($preset);
					$u_position = stripos($clean_preset,"u'");
					if ($u_position !== false && $u_position == 0) {
						$name = substr($clean_preset,2,-1);
					} else {
						$name = substr($clean_preset,1,-1);
					}
					$presetnames[] = $name;
				}
			}
			$presetnames = array_unique($presetnames);
			foreach ($presetnames as $name) {
				$presults[] = array('name'=>$name,'REF|SessionData|session'=>$sessionId);
			}
		}
		return $presults;
	}

	function getStagePositionFromScopeReference($Id,$table='AcquisitionImageData') {
		if ($table =='AcquisitionImageData') {
			$select_filename = ",a.`DEF_id` AS parent_imageId, a.`MRC|image` AS filename ";
			$join_filename = "";
		} else {
			$select_filename = ",a2.`DEF_id` AS parent_imageId, a2.`MRC|image` AS filename ";
			$join_filename = " left join AcquisitionImageTargetData t on t.`DEF_id`=a.`REF|AcquisitionImageTargetData|target` left join AcquisitionImageData a2 on a2.`DEF_id`=t.`REF|AcquisitionImageData|image` ";
		}
		$q="SELECT "
			."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) AS `unix_timestamp` "
			.$select_filename
			.",s.`SUBD|stage position|x` AS stage_x "
			.",s.`SUBD|stage position|y` AS stage_y "
			.",s.`SUBD|stage position|z` AS stage_z "
			."FROM `".$table."` a "
			."LEFT JOIN `ScopeEMData` s "
			."ON a.`REF|ScopeEMData|scope` = s.`DEF_id` "
			.$join_filename
			."WHERE a.`DEF_id`=".$Id ;
		$r = $this->mysql->getSQLResult($q);
		return $r[0] ?? null;
	}

	function getImageScopeValues($sessionId, $preset="", $scaler_fieldnames=array('intensity',), $xy_fieldnames=array('image shift',), $stats=false) {
		$wherepreset=($preset) ? "AND `p`.name='$preset'" : "";
		$select_q = "";
		foreach ($scaler_fieldnames as $fieldname) {
			$displayname = str_replace(' ','_',$fieldname);
			$select_q.= ",`s`.`".$fieldname."` AS `".$displayname."` ";
		};
		foreach ($xy_fieldnames as $fieldname) {
			$displayname= str_replace(' ','_',$fieldname);
			$select_q.= ",`s`.`SUBD|".$fieldname."|x` AS `".$displayname."_x` ";
			$select_q.= ",`s`.`SUBD|".$fieldname."|y` AS `".$displayname."_y` ";
			// pass also stage position z values
			$qz = ($fieldname == 'stage position') ? ",`s`.`SUBD|".$fieldname."|z` AS `".$displayname."_z` ":"";
			$select_q.= $qz;
		};
		$displayname = str_replace(' ','_',$fieldname);
		$q="SELECT "
		."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) AS `unix_timestamp`, "
		."`a`.`DEF_timestamp` AS `timestamp`, "
		."`p`.`name`, "
		."a.`DEF_id` AS image_id, "
		."CONCAT(`a`.`filename`,'.mrc') AS filename "
		.$select_q
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `PresetData` AS `p` "
		."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."LEFT JOIN `ScopeEMData` AS `s` "
		."ON (`s`.`DEF_id`=`a`.`REF|ScopeEMData|scope`) "
		."WHERE "
		."`a`.`REF|SessionData|session`=$sessionId "
		.$wherepreset;
		if ($stats) {
			$statsarray = array('v'=>$this->getStats($displayname, $q));
			return $statsarray;
		}
		return $this->mysql->getSQLResult($q);
	}

	function getImageScopeXYValues($sessionId, $preset="", $fieldname='image shift',$stats=false) {
		$wherepreset=($preset) ? "AND `p`.name='$preset'" : "";
		$displayname = str_replace(' ','_',$fieldname);
		// pass also stage position z values
		$qz = ($fieldname == 'stage position') ? ",`s`.`SUBD|".$fieldname."|z` AS `".$displayname."_z` ":"";
		$q="SELECT "
		."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) AS `unix_timestamp`, "
		."`a`.`DEF_timestamp` AS `timestamp`, "
		."`p`.`name`, "
		."a.`DEF_id` AS image_id, "
		."CONCAT(`a`.`filename`,'.mrc') AS filename, "
		."`s`.`SUBD|".$fieldname."|x` AS `".$displayname."_x`, "
		."`s`.`SUBD|".$fieldname."|y` AS `".$displayname."_y` "
		.$qz
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `PresetData` AS `p` "
		."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
		."LEFT JOIN `ScopeEMData` AS `s` "
		."ON (`s`.`DEF_id`=`a`.`REF|ScopeEMData|scope`) "
		."WHERE "
		."`a`.`REF|SessionData|session`=$sessionId "
		.$wherepreset;
		if ($stats) {
			$statsarray = array('x'=>$this->getStats($displayname."_x", $q),'y'=>$this->getStats($displayname."_y", $q));
			if ($fieldname == 'stage position')
				$statsarray['z'] = $this->getStats($displayname."_z", $q);
			return $statsarray;
		}
		return $this->mysql->getSQLResult($q);
	}

	function getZeroLossIceThickness($sessionId) {
		if ( !$this->mysql->isTable('ZeroLossIceThicknessData') ) return false;
 		$q="SELECT "
		. "a.DEF_id AS DEF_id, UNIX_TIMESTAMP(a.DEF_timestamp) AS unix_timestamp, filename, z.`slit mean`, z.`no slit mean`, z.thickness "
		. "FROM "
		. "AcquisitionImageData AS a INNER JOIN  SessionData AS s "
		. "ON a.`REF|SessionData|session` = s.DEF_id "
		. "INNER JOIN ZeroLossIceThicknessData AS z ON z.`REF|AcquisitionImageData|image` = a.DEF_id "
		. "WHERE "
		. "s.DEF_id = $sessionId ";
		return $this->mysql->getSQLResult($q);
	}

	function getObjIceThickness($sessionId) {
		if ( !$this->mysql->isTable('ObjIceThicknessData') ) return false;
 		$q="SELECT "
		. "a.DEF_id AS DEF_id, UNIX_TIMESTAMP(a.DEF_timestamp) AS unix_timestamp, "
		. "CONCAT(a.filename,'.mrc') AS filename, z.thickness, z.mfp, z.intensity, z.`vacuum intensity` "
		. "FROM "
		. "AcquisitionImageData AS a INNER JOIN  SessionData AS s "
		. "ON a.`REF|SessionData|session` = s.DEF_id "
		. "INNER JOIN ObjIceThicknessData AS z ON z.`REF|AcquisitionImageData|image` = a.DEF_id "
		. "WHERE "
		. "s.DEF_id = $sessionId ";
		return $this->mysql->getSQLResult($q);
	}

	function getZeroLossIceThicknessfromImage($sessionId,$imgId) {
		if ( !$this->mysql->isTable('ZeroLossIceThicknessData') ) return false;
 		$q="SELECT "
		. " z.thickness "
		. "FROM "
		. "AcquisitionImageData AS a INNER JOIN  SessionData AS s "
		. "ON a.`REF|SessionData|session` = s.DEF_id "
		. "INNER JOIN ZeroLossIceThicknessData AS z ON z.`REF|AcquisitionImageData|image` = a.DEF_id "
		. "WHERE "
		. "s.DEF_id = $sessionId  AND a.DEF_id = $imgId";
		return $this->mysql->getSQLResult($q);
	}

	function getObjIceThicknessfromImage($sessionId,$imgId) {
		if ( !$this->mysql->isTable('ObjIceThicknessData') ) return false;
 		$q="SELECT "
		. "z.thickness "
		. "FROM "
		. "AcquisitionImageData AS a INNER JOIN  SessionData AS s "
		. "ON a.`REF|SessionData|session` = s.DEF_id "
		. "INNER JOIN ObjIceThicknessData AS z ON z.`REF|AcquisitionImageData|image` = a.DEF_id "
		. "WHERE "
		. "s.DEF_id = $sessionId  AND a.DEF_id = $imgId";
		return $this->mysql->getSQLResult($q);
	}


	function getStats($field, $sub_q) {
			$q="select "
				."count(c.`$field`) as `nb`, "
				."min(c.`$field`) as `min`, "
				."max(c.`$field`) as `max`, "
				."avg(c.`$field`) as `avg`, "
				."stddev(c.`$field`) as `stddev` "
				."from ($sub_q) c ";
			$r = ($this->mysql->getSQLResult($q))[0] ?? null;
			return $r;
	}

	function getTimingStats($sessionId, $preset="") {
			$sub_q=$this->getTiming($sessionId, $preset="", true);
			if (empty($sub_q)) return array();
			$q="select "
				."f.name, count(f.name) as nb, "
				."sum(f.acquisitiontime) as time_in_sec, "
				."sec_to_time(sum(f.acquisitiontime)) as time, "
				."min(f.acquisitiontime) as min, "
				."max(f.acquisitiontime) as max, "
				."avg(f.acquisitiontime) as mean, "
				."stddev(f.acquisitiontime) as stdev "
				."from ($sub_q) f "
				."group by name ";
			return $this->mysql->getSQLResult($q);
	}

	function getPresetTiming($sessionId) {
		// This query gets time array of all images and the time difference
		// between this and next item that uses the same preset.
		$presets = $this->getDataTypes($sessionId);
		$diffarray = array();
		foreach ($presets as $pname) {
            if ($pname == 'manual') continue;
			$diffarray[$pname] = $this->_getPresetTimes($sessionId, $pname, 1000);
		}
		return $this->_calculatePresetStats($diffarray);
	}

	function _getPresetTimes($sessionId, $preset_name, $limit=1000) {
		// get timestamp of each version0 images of the preset.
		// limit is imposed because it becomes too slow for large session.
		$q= "SELECT "
			."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) AS `utime`, "
			."`a`.`DEF_timestamp` AS `timestamp`, "
			."`a`.`filename` AS `filename`, "
			."`a`.`version` AS `version` "
			."FROM `AcquisitionImageData` AS `a` "
			."LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id` = `a`.`REF|PresetData|preset`) "
			."WHERE `a`.`REF|SessionData|session` = $sessionId "
			."AND (`a`.`version`=0 or `a`.`version` is NULL) "
			#."AND (`a`.`version`=0) "
			."AND `p`.`name` like '".$preset_name."' "
			."ORDER BY `utime` DESC ";
			if ($limit !== false) {
				$q .=" LIMIT ".$limit." ";
			}
		$timearray = $this->mysql->getSQLResult($q);
		$diffarray = array();
		foreach($timearray as $i=>$time1) {
			if ($i == count($timearray)-1) break;
			$tdiff = $time1['utime'] - $timearray[$i+1]['utime'];
			$diffarray[] = $tdiff;
		}
		return $diffarray;
	}

	function _calculatePresetStats($diffarray) {
		$retarray = array();
		foreach ((array)$diffarray as $key=>$presetarray) {
			if (count($presetarray) < 2) continue;
			// median/min/max describe all gaps between images of this preset
			$all = array_stats($presetarray);
			// mean/stdev describe the typical time between images: gaps longer than
			// PAUSE_FACTOR x the median (breaks, overnight pauses) are left out
			$cutoff = self::PAUSE_FACTOR * $all['median'];
			$kept = ($all['median'] > 0) ? array_filter($presetarray, function($v) use ($cutoff) { return $v <= $cutoff; }) : $presetarray;
			$res1 = array_stats($kept);
			$retarray[$key]['name'] = $key;
			$retarray[$key]['time'] = round($res1['mean'],3);
			$retarray[$key]['mean'] = round($res1['mean'],3);
			$retarray[$key]['stdev'] = round($res1['stddev'],3);
			$retarray[$key]['median'] = round($all['median'],3);
			$retarray[$key]['max'] = round($all['max'],3);
			$retarray[$key]['min'] = round($all['min'],3);
			$retarray[$key]['npauses'] = count($presetarray) - count($kept);
		}
		return $retarray;
	}

	function getTiming($sessionId, $preset="", $getquery=false) {
		$ret = $this->_getTiming($sessionId, $preset, false);
		if (!empty($ret)) {
			$ret = $this->_getTiming($sessionId, $preset, $getquery,'target');
		} else {
			$ret = $this->_getTiming($sessionId, $preset, $getquery,'emtarget');
		}
		return $ret;
	}

	function _getTiming($sessionId, $preset="", $getquery=false, $target_data_type='target') {
		// This timing calculation checks time difference between
		// target start processing and image published, thus without
		// overhead from processing rejected targets nor autofilling etc.
		$target_table = ($target_data_type==='target') ? 'AcquisitionImageTargetData':'EMTargetData';
		$target_field = ($target_data_type==='target') ? 'REF|AcquisitionImageTargetData|target':'REF|EMTargetData|emtarget';
		$datatype=($preset) ? array($preset):$this->getDataTypes($sessionId);
		$sqlsiblings = array();
		foreach ($datatype as $preset) {
            if ($preset == 'manual') continue;
			$siblings=$this->getSiblingsfrompreset($sessionId, $preset);
			$presetorder=array();
			if ($siblings) {
				foreach($siblings as $sibling) {
					$presetorder[]=$sibling['s_preset'];
				}
			}
			$key = array_search($preset, $presetorder);
			$key -=1;
			if ($key<0)
				$key=0;
			$sibling=$siblings[$key] ?? null;
			$sibling_preset = ($sibling['s_preset'] ?? null) ?: $preset;
			$sqlsiblings[]="(`p`.`name` = '".$preset."' AND `s_p`.`name` = '".$sibling_preset."')";
		}
		// no presets to time (e.g. only 'manual', or unknown session)
		if (empty($sqlsiblings)) return ($getquery) ? '' : array();

			$where[] = "`a`.`REF|SessionData|session` = $sessionId";
			$where[] = "(`sibling`.`version`=0 or `sibling`.`version` is NULL) ";
			$where[] = "(`a`.`version`=0 or `a`.`version` is NULL) ";
			$where[] = "(".join(" OR ", $sqlsiblings).")";
			// --- quick hack for Square preset --- //
			if ($preset=="sq")
				$where[] = "`a`.`label`='Square' ";

		if ($preset) {
			$preselect = ", `p`.`name`, `p`.`magnification`";
			$prejoin = "LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`)";
			$prejoin .= "LEFT JOIN `PresetData` AS `s_p` ON (`s_p`.`DEF_id`=`sibling`.`REF|PresetData|preset`)";
		}

		if ($where)
			$sqlwhere = "WHERE ".implode(' AND ', $where);

		$sqldiff_a = "TIME_TO_SEC(TIMEDIFF(`a`.`DEF_timestamp`,`t`.`DEF_timestamp`))";
		$sqldiff_s = "TIME_TO_SEC(TIMEDIFF(`sibling`.`DEF_timestamp`,`t`.`DEF_timestamp`))";
		$q="SELECT "
		."UNIX_TIMESTAMP(`a`.`DEF_timestamp`) AS `unix_timestamp`, "
		."`a`.`DEF_timestamp` AS `timestamp`, "
		."`a`.`filename` AS `filename`, "
		."IF ($sqldiff_a > $sqldiff_s, $sqldiff_a-$sqldiff_s, $sqldiff_a) AS acquisitiontime"
		.$preselect
		."FROM "
		."`AcquisitionImageData` AS `a` "
		."LEFT JOIN `".$target_table."` AS `t` "
		."ON (`t`.`DEF_id`=`a`.`".$target_field."`) "
		."LEFT JOIN AcquisitionImageData AS `sibling` "
		."ON (`sibling`.`".$target_field."`=`t`.`DEF_id`) "
		.$prejoin
		.$sqlwhere;

		if ($getquery)
			return $q;
		return $this->mysql->getSQLResult($q);
	}

	function getRelatedStats($sessionId, $preset) {
		$prefs = $this->_getFinderPrefsArray();
		$all = array();
		foreach ($prefs as $v) {
			$r=$this->_getRelatedStats($sessionId, $preset, $v);
			$all = array_merge($all,$r);
		}
		return $all;
	}

	function _getRelatedStats($sessionId, $preset, $pref) {
		$preftable = $pref['table'];
		$ref = $pref['ref'];
		$q="SELECT "
			."`a`.`DEF_id` as `Id`, "
			."CONCAT(`a`.`filename`,'.mrc') AS filename, "
			."`istats`.`mean`, "
			."`h`.`DEF_id` as `prefId`, "
			."'".$preftable."' as pref_table, "
			."`parent`.`DEF_id` as `parentId`, "
			."`hstats`.`mean` AS `parent mean`, "
			."`hstats`.`thickness-mean` AS `parent thickness-mean` "
			."FROM "
			."`AcquisitionImageData` AS `a` "
			."LEFT JOIN `AcquisitionImageTargetData` AS `target` "
			."ON (`target`.`DEF_id`=`a`.`REF|AcquisitionImageTargetData|target`) "
			."LEFT JOIN `AcquisitionImageData` AS `parent` "
			."ON (`parent`.`DEF_id`=`target`.`REF|AcquisitionImageData|image`) "
			."LEFT JOIN `".$preftable."` AS `h` "
			."ON (`target`.`REF|AcquisitionImageData|image`=`h`.`REF|AcquisitionImageData|image`) "
			."LEFT JOIN `HoleStatsData` AS `hstats` "
			."ON (`h`.`DEF_id`=`hstats`.`REF|".$preftable."|".$ref."`) "
			."LEFT JOIN `PresetData` AS `p` "
			."ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) "
			."LEFT JOIN `AcquisitionImageStatsData` AS `istats` "
			."ON (`a`.`DEF_id`=`istats`.`REF|AcquisitionImageData|image`) "
			."WHERE "
			."`a`.`REF|SessionData|session` = '$sessionId' "
			."AND "
			."`parent`.`DEF_id` is not NULL "
			."AND "
			."`p`.`name` = '$preset' "
			."group by `hstats`.`DEF_id`";
		return $this->mysql->getSQLResult($q);
	}

	function getIceThickness($sessionId, $preset) {
		$prefs = $this->_getFinderPrefsArray();
		$all = array();
		foreach ($prefs as $v) {
			$r=$this->_getIceThickness($sessionId, $preset, $v);
			$all = array_merge($all,$r);
		}
		return $all;
	}

	function _getIceThickness($sessionId, $preset,$pref) {
		$preftable = $pref['table'];
		$ref = $pref['ref'];
		$q = "SELECT "
			."date_format(h.`DEF_timestamp`, '%Y-%d-%m %T') as `timestamp`, "
			."CONCAT(`a`.`filename`,'.mrc') AS filename, "
			.'`h`.`thickness-mean`, '
			.'`h`.`good` AS `good`, '
			.'`a`.`DEF_id` AS `image_id` '
			.'FROM '
			.'`HoleStatsData` AS `h` '
			.'LEFT JOIN `'.$preftable.'` AS `pref` ON (`pref`.`DEF_id`=`h`.`REF|'.$preftable.'|'.$ref.'`) '
			.'LEFT JOIN `AcquisitionImageData` AS `a` ON (`a`.`DEF_id`=`pref`.`REF|AcquisitionImageData|image`) '
			.'LEFT JOIN `PresetData` AS `p` ON (`p`.`DEF_id`=`a`.`REF|PresetData|preset`) '
			.'WHERE '
			."a.`REF|SessionData|session` = '$sessionId' "
			."AND "
			."`p`.`name`='$preset'";
		return $this->mysql->getSQLResult($q);
	}

	function readDataTree(&$arr_node,$Rq,$refname="",$recursive=true) {
		if ($Rq)
		while  ($row  =  mysqli_fetch_row($Rq))  {
			for  ($i=0;  $i<mysqli_num_fields($Rq);  $i++)  {
            $fieldInfo = mysqli_fetch_field_direct(($Rq), $i);
            $field = $fieldInfo->name;
				if (preg_match("%^REF\|%",$field)){
					$ref = preg_replace("%^REF\|%",'',$field);
					// NULL columns: preg_replace(null) gave '' (deprecated since PHP 8.1)
					$ref .= '|'.preg_replace("%'%","",$row[$i] ?? '');
					$refinfo = explode("|", $ref);
                    $refid = $refinfo[2];
                    if (!$refid) continue;
					$qref="select * from `$refinfo[0]` where `DEF_id`=".$refinfo[2];
					$Rqref = $this->mysql->SQLQuery($qref);
					if ($recursive)
					$this->readDataTree($arr_node,$Rqref,$refname.'|'.$refinfo[1],false);
				} else if (!preg_match("%^DEF_|^filename%",$field)){
					// filename not a field for image anymore
					$f = $refname.'|'.preg_replace("%SUBD\||ARRAY\||^SEQ\||^MRC\|%",'',$field);
					if (strstr($f,'defocus'))
						$this->formatDefocus($row[$i]);

					if (strstr($f,'pixelsize'))
						$this->formatPixelsize($row[$i]);

					if (strstr($f,'dose'))
						$this->formatDose($row[$i]);

					if (strstr($f,'exposure time'))
						$this->formatExposuretime($row[$i]);

					$f .= '|'.preg_replace("%'%","",$row[$i] ?? '');
					if (preg_match("%\n%i", $f)) {
						$f = preg_replace("%\n|\r%", " ", $f);
					}
					$nodes= explode("|", $f);
					$s="";
					foreach($nodes as $n) {
						$s .="/$n";
						if (!in_array($s, $arr_node)) {
							$arr_node[]=$s;
							continue;
						}
					}
				} else continue;
			}
		}
	}

	function formatStagePosition(&$position) {
		$position = format_micro_number($position);
		return $position;
	}

	function formatDefocus(&$defocus) {
		$defocus = format_micro_number($defocus);
		return $defocus;
	}

	function formatPixelsize(&$pixelsize, $is_diffraction=false) {
		if (!$is_diffraction)
			$pixelsize = format_angstrom_number($pixelsize);
		else
			$pixelsize = format_reciprocal_nano_number($pixelsize);
		return $pixelsize;
	}

	function formatDose(&$dose) {
		$dose = ($dose) ? number_format(($dose/1e20), 2,'.','').' e<SUP>&ndash;</SUP>/&Aring;<SUP>2</SUP>' : 'none' ;
		return $dose;
	}

	function formatExposuretime(&$time) {
		$time = formatnumber2decimal($time).' ms';
		return $time;
	}

	function formatHighTension(&$ht) {
		$ht .= " V";
		return $ht;
	}

	function formatMatrixValue(&$val) {
		$val = (empty($val)) ? $val : format_sci_number($val, 4, false);
		return $val;
	}

	function getDataTree($table, $id) {
	/**
	*	Build a javascript tree from a query result
	**/
		// ---  Default node is root
		$arr_node = array('/');
		$jsvar = array();
		$nodeId = array();
		$node = array();
		$nodeparent = array();
		// --- build a tree with '/' as separator

		$q="select * from $table
			where  `DEF_id` = \"$id\" ";
		$Rq = $this->mysql->SQLQuery($q);
		$this->readDataTree($arr_node,$Rq);
//		return $arr_node;
		$tree = "var Tree = new Array; ".$this->crlf;
		foreach ($arr_node as $k1=>$v1) {
			$jsvar[]="Tree[".($k1-1)."]";
			$nodeId[]=$k1;
			$nodeparent[]=0;
			$node[]=$v1;
		}
		foreach($nodeId as $i) {
			foreach($nodeId as $l) {
				if (preg_match ("%^".$node[$i].".+%", $node[$l])) {
					$nodeparent[$l]=$nodeId[$i];
					continue;
				}
			}
			$file = preg_replace ('%'.$node[$nodeparent[$i]].'%', "", $node[$i]);
			$file = preg_replace ("%^\/%","", $file);
			if ($i<>0)
				$tree .= $jsvar[$i]."=\"".$nodeId[$i]
				."|".$nodeparent[$i]."|".$file."|"
				."javascript:oc($nodeId[$i], $nodeparent[$i])"
				."\";".$this->crlf;
		}
		return $tree;
	}

	function insertBlob($sessionId, $imageId, $filename)  {
		$strfilehex = $this->file2hex($filename);
		$q = 'Insert into `ImageBlob` '
			.'(`sessionId`, `imageId`, `filename`, `imageBlob`) '
			.' Values '
			.'('.$sessionId.', '.$imageId.', "'.$filename.'", '
			.$strfilehex.');'."\n";
		return $q; // $this->mysql->SQLQuery($q, True);
	}

	function file2hex($filename) {
		if (is_file($filename))
			return '0x'.bin2hex(file_get_contents($filename));
		else
			return false;
	}

	function getviewerlog($type, $ip="") {
		if (!$this->mysql->SQLTableExists('viewer_log'))
			return array();
		$where = array();
		if ($ip) {
			$where[] = "`ip`='".$ip."'";
		}
		$sql_where = ($where) ? "WHERE ".join(' OR ', $where) : "";
		$sql_select = "`l`.`ip`, `l`.`url`, `l`.`sessionId`, `s`.`name`, `s`.`comment`";
		$sql_date = "date_format(max(`l`.`timestamp`), '%d %M %Y') as `timestamp`";
		$sql_order_date = "order by `l`.`timestamp` DESC";
		$sql_nb = "count(`l`.`sessionId`) as `nb`";
		$sql_order_nb = "order by `nb` DESC";
		$sql_limit = " limit 5";

		if ($type=="most")

		$q =	"SELECT $sql_select, $sql_nb FROM `viewer_log` AS `l` "
			."LEFT JOIN `SessionData` AS `s` ON (`s`.`DEF_id`=`l`.`sessionId`) "
			.$sql_where
			." group by `l`.`sessionId` "
			.$sql_order_nb.$sql_limit;
		else
		$q =	"SELECT $sql_select, $sql_date FROM `viewer_log` AS `l` "
			."LEFT JOIN `SessionData` AS `s` ON (`s`.`DEF_id`=`l`.`sessionId`) "
			.$sql_where
			." group by `l`.`sessionId` "
			.$sql_order_date.$sql_limit;

		return $this->mysql->getSQLResult($q);
	}

	function getLoggerData($where=array(), $order="", $limit="" ) {
		$field = array ('DEF_id', 'DEF_timestamp','name', 'thread', 'created', 'process', 'module', 'filename', 'levelno', 'pathname', 'lineno', 'message', 'levelname');
		$field = array ('levelname', 'DEF_timestamp','name', 'message' );
		$parameters['field'] = $field;
		$parameters['table'] = 'LoggerRecordData';
		$parameters['where'] = $where;
		$parameters['order'] = $order;
		$parameters['limit'] = $limit;

		return $this->mysql->getData($parameters);
	}

	function setImageDeletionStatus($imageId,$sessionId, $newstatus) {
		$query = 'SELECT status from viewer_del_image '
			.'WHERE `imageId`='.$imageId.' ';
		$results = $this->mysql->getSQLResult($query);
		if ($results) {
			$status = $results[0]['status'];
			# deleted status can not be reverted
			if ($status == 'deleted')
				return;
			$q="delete from `viewer_del_image` where imageId=$imageId ";
			 $this->mysql->SQLQuery($q);
		}
		if ($newstatus != '') {
			//$data['username']=$username;
			$data['imageId']=$imageId;
			$data['sessionId']=$sessionId;
			$data['status']=$newstatus;
			$table='viewer_del_image';
			$this->mysql->SQLInsertIfnotExists($table, $data);
		}
	}

	function getDeletionList($status=1) {
		$query = 'SELECT a.filename, '
			.'s.`image path` as path, '
			.'v.* '
			.' from `AcquisitionImageData` a '
			.'LEFT JOIN `SessionData` s ON a.`REF|SessionData|session`=s.`DEF_id` '
			.'LEFT JOIN `viewer_del_image` v ON v.`imageId`=a.`DEF_id` '
			.'WHERE v.`status`="marked" ';
		$results = $this->mysql->getSQLResult($query);
		$filearray = array();
		if ($results) {
			foreach ($results as $r) {
				$filepath = $r['path'].'/'.$r['filename'].'.mrc';
				$r['filepath']=$filepath;
				if (file_exists($filepath) && $status==1) {
					$filearray[] = $r;
				} else {
					if (!file_exists($filepath) && $status==0)
						$filearray[] = $r;
				}
			}
		}
		return $filearray;
	}

#--------------Target and TargetList------------------
	function getTargetListFromImage($imgId) {
		//targetlist this image is from
		$q="SELECT t.`REF|ImageTargetListData|list` as tlist, tl.mosaic, tl.label, "
			."tl.`REF|SessionData|session` as session, "
			."a.`REF|ImageListData|list` as ilist from AcquisitionImageData a "
			."LEFT JOIN AcquisitionImageTargetData t "
			."ON a.`REF|AcquisitionImageTargetData|target`=t.DEF_id "
			."LEFT JOIN ImageTargetListData tl "
			."ON t.`REF|ImageTargetListData|list`=tl.DEF_id "
			."where a.`DEF_id`=".$imgId." ";
	$r = ($this->mysql->getSQLResult($q))[0] ?? null;
	return $r;
	}

	function getNewTargetsOnImage($imgId) {
		//All targets from the parent image.
		$q="SELECT t.`DEF_id` as tid, t.`number`, a.filename, "
			."t.`REF|ImageTargetListData|list` as tlist from AcquisitionImageTargetData t "
			."LEFT JOIN AcquisitionImageData a "
			."ON t.`REF|AcquisitionImageData|image`=a.DEF_id "
			."where a.`DEF_id`=".$imgId." "
			."AND t.status like 'new' GROUP BY t.`number` ";
		$r=$this->mysql->getSQLResult($q);
		return $r;
	}

	function getDequeuedByTargetList($tlistId) {
		$q="SELECT t.`DEF_id` as id, t.`REF|QueueData|queue` as qid, "
			."t.`REF|ImageTargetListData|list` as tlist from DequeuedImageTargetListData t "
			."where t.`REF|ImageTargetListData|list`=".$tlistId." ";
		$r=$this->mysql->getSQLResult($q);
		return $r;
	}

	function getDoneByTargetList($tlistId) {
		$q="SELECT t.`DEF_id` as id, "
			."t.`REF|ImageTargetListData|list` as tlist from DoneImageTargetListData t "
			."where t.`REF|ImageTargetListData|list`=".$tlistId." ";
		$r=$this->mysql->getSQLResult($q);
		return $r;
	}

	function getVersionZeroImage($imgId) {
		$q="SELECT a.`DEF_id` from AcquisitionImageData a "
			."LEFT JOIN AcquisitionImageData a1 "
			."ON a.`REF|AcquisitionImageTargetData|target`=a1.`REF|AcquisitionImageTargetData|target` "
			."where a1.DEF_id=".$imgId." AND a.`version`=0 "
			."";
		$r=$this->mysql->getSQLResult($q);
		if ($r) return $r[0]['DEF_id'];
	}

	function saveDoneTargetList($sessionId, $tlistId) {
			// mark ImageTargetList as done
			$table = 'DoneImageTargetListData';
			$data = array();
			$data['REF|ImageTargetListData|list'] = $tlistId;
			$data['REF|SessionData|session'] = $sessionId;
			$this->mysql->SQLInsert($table, $data);
	}

	function getRecentImageData($sessionId) {
		$limit = " limit 1 ";
		$q = "SELECT *,UNIX_TIMESTAMP(`DEF_timestamp`) as unix_timestamp FROM AcquisitionImageData WHERE `REF|SessionData|session`=".$sessionId." "
				."ORDER BY `DEF_id` DESC".$limit.";";
		$results=$this->mysql->getSQLResult($q);
		if (is_array($results)) return $results[0];
		// no data.
		return false;
	}

	function getTargetPtolemySquares($sessionId, $targetId) {
		//Find ptolemy squares from this target
		$q = "SELECT target.`number` as 'tnumber', link.`REF|PtolemySquareData|ptolemy` as ptolemy_square_id "
				."From PtolemySquareStatsLinkData as link "
				."INNER JOIN SquareStatsData as stats "
				."ON stats.`DEF_id` = link.`REF|SquareStatsData|stats` "
				."INNER JOIN AcquisitionImageTargetData as target "
				."ON target.`REF|SquareStatsData|square` = stats.`DEF_id` "
				."WHERE target.`DEF_id`=".$targetId." "
				."AND target.`REF|SessionData|session`=".$sessionId." "
				."ORDER BY ptolemy_square_id ASC;";
		return $this->mysql->getSQLResult($q);
	}

	function getPtolemyScoreHistoryData($sessionId, $tile_imageId=null, $ptolemy_squareId=null, $tnumber=null, $set_number=null) {
		if ( !$this->mysql->isTable('PtolemyScoreHistoryData') ) return false;
		//Return scores history of ptolemy squares
		$tile_where = ($tile_imageId == null) ? '':'AND square.`tile_id`='.$tile_imageId.' ';
		$square_where = ($ptolemy_squareId == null) ? '':'AND square.`DEF_id`='.$ptolemy_squareId.' ';
		$tnumber_where = ($tnumber == null) ? '':'AND target.`number`='.$tnumber.' ';
		$set_where = ($set_number == null) ? '':'AND score.`set_number`='.$set_number.' ';
		$q = "SELECT target.`number` as 'tnumber', target.`DEF_id` as `tId`, "
				."square.`DEF_id` as 'p_sqId', square.`tile_id` as 'tile_id', "
				."score.*,UNIX_TIMESTAMP(score.`DEF_timestamp`) as unix_timestamp "
				."FROM PtolemyScoreHistoryData as score "
				."INNER JOIN PtolemySquareData as square "
				."ON score.`REF|PtolemySquareData|square` = square.`DEF_id` "
				."INNER JOIN PtolemySquareStatsLinkData as link "
				."ON score.`REF|PtolemySquareData|square` = link.`REF|PtolemySquareData|ptolemy` "
				."INNER JOIN SquareStatsData as stats "
				."ON stats.`DEF_id` = link.`REF|SquareStatsData|stats` "
				."INNER JOIN AcquisitionImageTargetData as target "
				."ON target.`REF|SquareStatsData|square` = stats.`DEF_id` "
				."WHERE "
				."score.`REF|SessionData|session`=".$sessionId." "
				.$tile_where
				.$square_where
				.$tnumber_where
				.$set_where
				."GROUP BY score.`DEF_id` "
				."ORDER BY score.`DEF_id` ASC;";
		$results=$this->mysql->getSQLResult($q);
		return $results;
	}

	function getSquareTargetScores($sessionId, $tile_imageId) {
		/* return score info at each set number on the tile image
		*/
		$score_data = $this-> getPtolemyScoreHistoryData($sessionId, $tile_imageId);
		// targets sorted by target number
		$tnumbers = array();
		$tIds = array();
		$all_data = array();
		$timestamps = array();
		$sets = array();
		foreach ($score_data as $s) {
			if (!in_array($s['set_number'],$sets)) {
				$timestamps[] = $s['unix_timestamp'];
				$sets[] = $s['set_number'];
			}
			if (!in_array($s['tId'],$all_tIds)) {
				$tIds[] = $s['tId'];
				$tnumbers[]=$s['tnumber'];
			}
		}
		for ($i=0; $i < count($sets); $i++) {
			$data=array('unix_timestamp'=> $score_data[$i]['unix_timestamp']);
			$s = $score_data[$i];
			for ($j=0; $j < count($tIds); $j++) {
				$targetId = $tIds[$j];
				$tnumber = $tnumbers[$j];
				// get score for the specific target and set number
				$t_data = $this-> getPtolemyScoreHistoryData($sessionId, $tile_imageId, null, $tnumber, $sets[$i]);
				// should only has one $t_data;
				if (is_array($t_data) && count($t_data) > 0) {
					$data[$tnumber] = $t_data[0];
					$data['set_number'] = $sets[$i];
				}
			}
			$all_data[] = $data;
		}
		return $all_data;
	}

	function getTargetNumberByOrderOnTileImage($sessionId, $imgId) {
		// targets sorted by target number
		$targets = $this->getImageTargets($imgId, $type="acquisition");
		if (!is_array($targets) || count($targets) == 0) return array(array('timestamp'=>time(),'0'=>0));
		//
		$tnumbers = array();
		foreach ($targets as $t) {
			$tnumbers[]=$t['tnumber'];
		}
		$recent_image = $this-> getRecentImageData($sessionId);
		$max_unix_timestamp = ($recent_image) ? $recent_image['unix_timestamp']: false;
		$targetlistId = $targets[0]['tlist'];
		$all_targets_in_list = $this->getTargetsFromTargetListId($targetlistId,$targettype='acquisition');
		$all_target_order_data = $this->getTargetOrder($sessionId,$targetlistId,true);
		//oldest is at the front
		$all_target_order_data = array_reverse($all_target_order_data);
		$all_target_orders = array();
		foreach ($all_target_order_data as $order_data) {
			// only process order data with more than one item in the order list.
			if (strlen($order_data['SEQ|order']) > 2) {
				$order = array_map('intval', explode(",",substr($order_data['SEQ|order'],1,-1)));
			} else {
				continue;
			}
			// don't show after data collection stops
			if ($max_unix_timestamp && $max_unix_timestamp < $order_data['unix_timestamp'])
				continue;
			$all_target_orders[] = array('unix_timestamp'=>$order_data['unix_timestamp'],'order'=>$order);
		}
		$all_data = array();
		foreach ($all_target_orders as $order_data) {
			$data = array();
			$data['unix_timestamp'] = $order_data['unix_timestamp'];
			$i = 0;
			foreach ($order_data['order'] as $t) {
				if (in_array($t + 0, $tnumbers)) {
					$data[$i] = $t + 0;
					$i = $i + 1;
				}
			}
			// all_data contains only target order on this tile.
			$all_data[] = $data;
		}
		return $all_data;
	}

	function saveTargetOrder($sessionId, $tlistId, $order_str) {
			// save target order in a targetlist
			$table = 'TargetOrderData';
			$data = array();
			$data['REF|ImageTargetListData|list'] = $tlistId;
			$data['REF|SessionData|session'] = $sessionId;
			$data['SEQ|order'] = $order_str;
			$this->mysql->SQLInsert($table, $data);
	}

	function getTargetOrder($sessionId, $tlistId, $get_all=false) {
		//Return target order in array
		if ( !$this->mysql->isTable('TargetOrderData') ) return false;
		$limit = ($get_all) ? "":" limit 1 ";
		$q = "SELECT *,UNIX_TIMESTAMP(`DEF_timestamp`) as unix_timestamp FROM TargetOrderData WHERE `REF|SessionData|session`=".$sessionId." "
				."AND `REF|ImageTargetListData|list`=".$tlistId." "
				."ORDER BY `DEF_id` DESC".$limit.";";
		$results=$this->mysql->getSQLResult($q);
		if (is_array($results) && !$get_all) return $results[0];
		if (is_array($results) && $get_all) return $results;
		// no data.
		return false;
	}

	function getNewTargetsFromAtlasImageList($ilId) {
		return $this->_getStatusTargetsFromAtlasImageList($ilId, 'new');
	}

	function _getStatusTargetsFromAtlasImageList($ilId, $status) {
		//All images in the mosaic atlas belongs to the same image list.
		//All targets from the atlas are from a targetlist without parent image.
		$q="SELECT t.`DEF_id` as tid, t.status, t.`number`, a.filename, "
			."t.`REF|ImageTargetListData|list` as tlist from AcquisitionImageData a "
			//Use inner join because target might not have parent image
			."INNER JOIN AcquisitionImageTargetData t "
			."ON t.`REF|AcquisitionImageData|image`=a.DEF_id "
			."WHERE a.`REF|ImageListData|list`=".$ilId." "
			."AND t.status like '".$status."' GROUP BY t.`number` ";
		$r=$this->mysql->getSQLResult($q);
		return $r;
	}

	function getTargetsFromTargetListId($targetlistId,$targettype='acquisition') {
		$news = $this->getTargetsByStatusInTargetList($targetlistId,'new', $targettype);
		if (empty($dones)) return $news;
	}

	function getTargetsByStatusInTargetList($targetlistId,$status, $targettype='acquisition') {
		$q="SELECT "
			."MAX(`t`.`DEF_id`) as tid, `t`.`number` "
			."FROM "
			."`AcquisitionImageTargetData` AS `t` "
			."LEFT JOIN `ImageTargetListData` AS `itlist` ON" ."(`itlist`.`DEF_id`=`t`.`REF|ImageTargetListData|list`) "
			."WHERE "
			." t.`REF|ImageTargetListData|list` = ".$targetlistId." "
			."AND t.`type` LIKE  '".$targettype."' "
			."AND t.`status` LIKE '".$status."' "
			."GROUP BY t.`number` ORDER BY t.`number` "
			."";
		$result = $this->mysql->getSQLResult($q);
		return $result;
	}

	function getTargetStatus($targetlistId, $target_number) {
		// get most recent target status of the target number
		$q="SELECT status FROM `AcquisitionImageTargetData` WHERE "
			."`REF|ImageTargetListData|list`=".$targetlistId." AND "
			."`number`=".$target_number." "
			." ORDER BY `DEF_id` DESC limit 1 "
			."";
		$result = $this->mysql->getSQLResult($q);
		if ($result) return $result[0]['status'];
	}

	function updateTargetStatus($targetId, $status) {
		// update target status by inserting new one since we always look
		// for the most recent.
		$q="SELECT * FROM `AcquisitionImageTargetData` WHERE `DEF_id`=".$targetId
			."";
		$results = $this->mysql->getSQLResult($q);
		$data = $results[0];
		//aborted is the most likely status to update to.
		unset($data['DEF_id']);
		unset($data['DEF_timestamp']);
		$data['status']=$status;
		foreach (array_keys($data) as $k) {
			if (is_null($data[$k])) unset($data[$k]);
		}
		$this->mysql->SQLInsert('AcquisitionImageTargetData', $data);
	}
	function getDeQueuedTargetListIds($sessionId,$qtype,$limit=100) {
		$q="SELECT distinct "
			."dqlist.`REF|ImageTargetListData|list` as doneid "
			."FROM "
			."`DequeuedImageTargetListData` AS `dqlist` "
			."LEFT JOIN `QueueData` AS `q` ON (`q`.`DEF_id`=`dqlist`.`REF|QueueData|queue`) "
			."where "
			."`q`.`REF|SessionData|session`=".$sessionId." "
			."AND "
			."`q`.`label` LIKE '".$qtype."' "
			."order by doneid desc limit ".$limit." "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getTargetListInfo($list) {
		$q = 'SELECT '
			.'a . `filename` , count( * ) as count FROM `AcquisitionImageData` as a '
			.' LEFT JOIN `ImageTargetListData` as l '
			.' ON a . DEF_id = l . `REF|AcquisitionImageData|image` '
			.' LEFT JOIN `AcquisitionImageTargetData` t '
			.' ON l . `DEF_id` = t . `REF|ImageTargetListData|list` '
			.' WHERE l . `DEF_id` = '.$list.' '
			.' AND t.`status`= "new" '
			.' GROUP BY a . `DEF_id`  ';
		$r = $this->mysql->getSQLResult($q);
		return $r;
	}

	function getQueueTargetListIds($sessionId,$qtype,$limit=100) {
		$has_Data = $this->mysql->isTable('QueueData');
			if (!$has_Data) return array();

		$whereqtype = "";
		if ($qtype)
			$whereqtype = ""
			."AND "
			."`q`.`label` LIKE '".$qtype."' ";
		$q="SELECT distinct "
			."itlist.`DEF_id` as itlid "
			."FROM "
			."`ImageTargetListData` AS `itlist` "
			."LEFT JOIN `QueueData` AS `q` ON (`q`.`DEF_id`=`itlist`.`REF|QueueData|queue`) "
			."where "
			."`q`.`REF|SessionData|session`=".$sessionId." "
			.$whereqtype
			."AND "
			."`itlist`.`REF|QueueData|queue` > 0 "
			."order by itlid desc limit ".$limit." "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getNonQueueNodeSpecIds($sessionId) {
		if (!$this->mysql->FieldExists('ImageTargetListData','REF|NodeSpecData|node')) return array();
		$q="SELECT distinct "
			."`REF|NodeSpecData|node` as nodeId "
			."FROM ImageTargetListData "
			."WHERE `REF|SessionData|session`=$sessionId "
			."AND "
			." mosaic=0 "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getNonQueueTargetListIds($sessionId,$nodeId, $mosaic=0,$limit=1000) {
		$q="SELECT distinct "
			."itlist.`DEF_id` as itlid "
			."FROM "
			."`ImageTargetListData` AS `itlist` "
			."where "
			."`itlist`.`REF|SessionData|session`=".$sessionId." "
			."AND "
			." `itlist`.`REF|NodeSpecData|node`=".$nodeId." "
			."AND "
			." `itlist`.mosaic=".$mosaic." "
			."AND "
			."`itlist`.`REF|QueueData|queue` is Null "
			."order by itlid desc limit ".$limit." "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getNonQueueDoneTargetListIds($sessionId,$nodeId, $mosaic=0,$limit=1000) {
		$q="SELECT distinct "
			."itlist.`DEF_id` as itlid "
			."FROM "
			."`ImageTargetListData` AS `itlist` "
			."RIGHT JOIN `DoneImageTargetListData` donelist "
			."ON donelist.`REF|ImageTargetListData|list`=itlist.`DEF_id` "
			."where "
			."`itlist`.`REF|SessionData|session`=".$sessionId." "
			."AND "
			." `itlist`.`REF|NodeSpecData|node`=".$nodeId." "
			."AND "
			." `itlist`.mosaic=".$mosaic." "
			."AND "
			."`itlist`.`REF|QueueData|queue` is Null "
			."order by itlid desc limit ".$limit." "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getCountFromTargetListId($targetlistId,$status,$targettype='acquisition') {
		$q="SELECT "
			."count(`t`.`DEF_id`) as Count "
			."FROM "
			."`AcquisitionImageTargetData` AS `t` "
			."LEFT JOIN `ImageTargetListData` AS `itlist` ON" ."(`itlist`.`DEF_id`=`t`.`REF|ImageTargetListData|list`) "
			."WHERE "
			." t.`REF|ImageTargetListData|list` = ".$targetlistId." "
			."AND t.`type` LIKE  '".$targettype."' "
			."AND t.`status` LIKE '".$status."' "
			//."AND t.`version` = 0 "
			."GROUP BY t.`number` "
			."";
		$result = $this->mysql->getSQLResult($q);
		if ($result) {
			return count($result);
		} else {
			return;
		}
	}

	function getCountsFromImageTargetLists($itls,$targettype='acquisition') {
		$counts = array();
		foreach ($itls as $itl) {
			$count = $this->getCountFromTargetListId($itl,'new',$targettype);
			array_push($counts, $count);
		};
		$result = array_reduce($counts,"rsum");
		if (!$result) $result=0;
		return $result;
	}

	function getTargetNodeAliases($sessionId) {
		$nodeIds = $this->getNonQueueNodeSpecIds($sessionId);
		if (empty($nodeIds)) return false;
		$results = array();
		foreach ($nodeIds as $item) {
			$id = $item['nodeId'];
			$q = "SELECT * from NodeSpecData where `DEF_id`=".$id." ";
			$result = $this->mysql->getSQLResult($q);
			$results[$id] = $result[0]['alias'];
		}
		return $results;
	}

	function getNonQueueCountResults($sessionId) {
		$nodes = $this->getTargetNodeAliases($sessionId);
		if (empty($nodes)) return;
		$results = array();
		foreach ($nodes as $id=>$nodename) {
			if (empty($id)) continue;
				$results[$nodename] = $this->getNonQueueCountResultsFromNodeId($sessionId, $id);
		}
		return $results;
	}

	function getNonQueueCountResultsFromNodeId($sessionId, $nodeId) {
		// The while loop makes it faster if the total number is large (long session)
		// but most of the targets are done as it should be in normal situation.
		$limit = 200;
		while (true) {
			$sqldataTList = $this->getNonQueueTargetListIds($sessionId,$nodeId,0,$limit);

			// Test to see if there are more than the limit number of queue targetlist
			$oversqldataTList = $this->getNonQueueTargetListIds($sessionId,$nodeId,0,$limit+1);
			$pretext = (count($oversqldataTList) > count($sqldataTList)) ? '> ':'= ';
			if (empty($sqldataTList)) return false;

			// Unprocessed/Active queue is the difference of the two lists
			$doneitls = array();
			$allitls = array();
			//get done targetlist.
			$sqldataDoneList = $this->getNonQueueDoneTargetListIds($sessionId,$nodeId,0,$limit);
			if (is_array($sqldataDoneList) && count($sqldataDoneList)) {
				foreach ($sqldataDoneList as $d) {
					array_push($doneitls,$d['itlid']);
				};
			}
			foreach ($sqldataTList as $d) {
				array_push($allitls,$d['itlid']);
			};

			$activeitls = array_diff($allitls,$doneitls);
			if (count($activeitls) == $limit) {
				$limit = (int)($limit * 1.5);
			} else {
				break;
			}
		}

		foreach (array('acquisition',) as $ttype) {
			$sqldataTime = $this->getTargetListProcessTimeData($sessionId,$nodeId,$ttype,$limit);
			$totalActive = $this->getCountsFromImageTargetLists($activeitls,$ttype);
			$totalNew = $this->getCountsFromImageTargetLists($allitls,$ttype);
			$totalDone = 0;
			$totalTime = 0;
			$totalDoneInActive = 0;
			// Some targets in the active target list may have been processed
			foreach ($activeitls as $d) {
				$totalDoneInActive += $this->getCountFromTargetListId($d,'done',$ttype);
				$totalDoneInActive += $this->getCountFromTargetListId($d,'aborted',$ttype);
			}
			$totalActive -= $totalDoneInActive;

			// Total Done include only  non-aborted done targets
			foreach ($sqldataTime as $d) {
				$totalDone = $totalDone + $d['QueueCount'];
				$totalTime = $totalTime + $d['QueueTime'];
			}
			if ($totalDone > 0) {
				$avgtime = ($totalTime / $totalDone);
				$esttime= ($totalActive) * $avgtime;
			} else {
				$avgtime = 0;
				$esttime = 0;
			}
			$qcount_by_targettype[$ttype] = array($pretext,$totalNew,$totalActive,(int)($avgtime), (int)($esttime));
		}
		return $qcount_by_targettype['acquisition'];
	}

	function getCountsFromNonQueueTargetLists($sessionId,$targettype,$mosaic=0, $limit=1000) {
		//This gives all status
		$sqldataTList = $this->getNonQueueTargetListIds($sessionId,$nodeId,$mosaic,$limit);
		$allitls = array();
		foreach ($sqldataTList as $d) {
			array_push($allitls,$d['itlid']);
		};
		$count = $this->getCountsFromImageTargetLists($allitls,$targettype);
		return $count;
	}

	function getTargetListProcessTimeData($sessionId,$nodeId,$targettype='acquisition',$limit=100) {
		// This query does not include target adjustment time since it is a target
		// on the original not the reacquired image
		$q="SELECT "
			."	proc.QueueOn as queue,"
			."	done.QueueCount as QueueCount, "
			."	(done.time-proc.time) as QueueTime "
			."FROM "
			."	(SELECT "
			."		min(UNIX_timestamp(`t`.`DEF_timestamp`)) as time, "
			."		`t`.`REF|AcquisitionImageData|image` as QueueOn, "
			."		count(`t`.`REF|AcquisitionImageData|image`) as QueueCount "
			."	FROM "
			."		`AcquisitionImageTargetData` AS `t` "
			."		LEFT JOIN `ImageTargetListData` AS `itlist` ON" ."(`itlist`.`DEF_id`=`t`.`REF|ImageTargetListData|list`) "
			."	WHERE "
			."		t.`REF|SessionData|session` = ".$sessionId." "
			."		AND t.`type` LIKE '".$targettype."' "
			."		AND t.`status` LIKE 'processing' "
			."		AND itlist.`REF|NodeSpecData|node` = ".$nodeId." "
			."	group by t.`REF|AcquisitionImageData|image`) AS proc, "
			."	(SELECT "
			."		max(UNIX_timestamp(`t`.`DEF_timestamp`)) as time, "
			."		`t`.`REF|AcquisitionImageData|image` as QueueOn, "
			."		count(`t`.`REF|AcquisitionImageData|image`) as QueueCount "
			."	FROM "
			."		`AcquisitionImageTargetData` AS `t` "
			."		LEFT JOIN `ImageTargetListData` AS `itlist` ON" ."(`itlist`.`DEF_id`=`t`.`REF|ImageTargetListData|list`) "
			."	WHERE "
			."		t.`REF|SessionData|session` = ".$sessionId." "
			."		AND t.`type` LIKE '".$targettype."' "
			."		AND t.`status` LIKE 'done' "
			."		AND itlist.`REF|NodeSpecData|node` = ".$nodeId." "
			."	group by t.`REF|AcquisitionImageData|image`) AS done "
			."WHERE "
			."	proc.QueueOn=done.QueueOn "
			."order by queue desc limit ".$limit." "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getQueueTimeData($sessionId,$qtype,$targettype='acquisition',$limit=100) {
		// This query does not include target adjustment time since it is a target
		// on the original not the reacquired image
		$q="SELECT "
			."	proc.QueueOn as queue,"
			."	done.QueueCount as QueueCount, "
			."	(done.time-proc.time) as QueueTime "
			."FROM "
			."	(SELECT "
			."		min(UNIX_timestamp(`t`.`DEF_timestamp`)) as time, "
			."		`t`.`REF|AcquisitionImageData|image` as QueueOn, "
			."		count(`t`.`REF|AcquisitionImageData|image`) as QueueCount "
			."	FROM "
			."		`AcquisitionImageTargetData` AS `t` "
			."		LEFT JOIN `ImageTargetListData` AS `itlist` ON" ."(`itlist`.`DEF_id`=`t`.`REF|ImageTargetListData|list`) "
			."		LEFT JOIN `QueueData` AS `q` ON (`q`.`DEF_id`=`itlist`.`REF|QueueData|queue`) "
			."	WHERE "
			."		q.`REF|SessionData|session` = ".$sessionId." "
			."		AND t.`type` LIKE '".$targettype."' "
			."		AND t.`status` LIKE 'processing' "
			."		AND q.`label` LIKE '".$qtype."' "
			."	group by t.`REF|AcquisitionImageData|image`) AS proc, "
			."	(SELECT "
			."		max(UNIX_timestamp(`t`.`DEF_timestamp`)) as time, "
			."		`t`.`REF|AcquisitionImageData|image` as QueueOn, "
			."		count(`t`.`REF|AcquisitionImageData|image`) as QueueCount "
			."	FROM "
			."		`AcquisitionImageTargetData` AS `t` "
			."		LEFT JOIN `ImageTargetListData` AS `itlist` ON" ."(`itlist`.`DEF_id`=`t`.`REF|ImageTargetListData|list`) "
			."		LEFT JOIN `QueueData` AS `q` ON (`q`.`DEF_id`=`itlist`.`REF|QueueData|queue`) "
			."	WHERE "
			."		q.`REF|SessionData|session` = ".$sessionId." "
			."		AND t.`type` LIKE '".$targettype."' "
			."		AND t.`status` LIKE 'done' "
			."		AND q.`label` LIKE '".$qtype."'  "
			."	group by t.`REF|AcquisitionImageData|image`) AS done "
			."WHERE "
			."	proc.QueueOn=done.QueueOn "
			."order by queue desc limit ".$limit." "
			."";
		return $this->mysql->getSQLResult($q);
	}

	function getQueueTypes($sessionId) {
		$has_Data = $this->mysql->isTable('QueueData');
		if (!$has_Data) return array();
		$q="SELECT "
			."`label`,`DEF_id` as id FROM QueueData where `REF|SessionData|session` = ".$sessionId."";
		return $this->mysql->getSQLResult($q);
	}

	function getQueueCountResultByQueueType($sessionId,$qtype) {
		// The while loop makes it faster if the total number of queue is large (long session)
		// but most of the queue are done as it should be in normal situation.
		$limit = 200;
		while (true) {
			$sqldataDqList = $this->getDeQueuedTargetListIds($sessionId,$qtype,$limit);
			$sqldataTList = $this->getQueueTargetListIds($sessionId,$qtype,$limit);

			// Test to see if there are more than the limit number of queue targetlist
			$oversqldataTList = $this->getQueueTargetListIds($sessionId,$qtype,$limit+1);
			$pretext = (count($oversqldataTList) > count($sqldataTList)) ? '> ':'= ';
			if (empty($sqldataTList)) return false;

			// Unprocessed/Active queue is the difference of the two lists
			$doneitls = array();
			$allitls = array();
			foreach ($sqldataDqList as $d) {
				array_push($doneitls,$d['doneid']);
			};
			foreach ($sqldataTList as $d) {
				array_push($allitls,$d['itlid']);
			};

			$activeitls = array_diff($allitls,$doneitls);
			if (count($activeitls) == $limit) {
				$limit = (int)($limit * 1.5);
			} else {
				break;
			}
		}
		foreach (array('acquisition','focus') as $ttype) {
			$sqldataTime = $this->getQueueTimeData($sessionId,$qtype,$ttype,$limit);
			$totalActive = $this->getCountsFromImageTargetLists($activeitls,$ttype);
			$totalNew = $this->getCountsFromImageTargetLists($allitls,$ttype);
			$totalDone = 0;
			$totalTime = 0;
			$totalDoneInActive = 0;
			// Some targets in the active target list may have been processed
			foreach ($activeitls as $d) {
				$totalDoneInActive += $this->getCountFromTargetListId($d,'done',$ttype);
				$totalDoneInActive += $this->getCountFromTargetListId($d,'aborted',$ttype);
			}
			$totalActive -= $totalDoneInActive;

			// Total Done include only  non-aborted done targets
			foreach ($sqldataTime as $d) {
				$totalDone = $totalDone + $d['QueueCount'];
				$totalTime = $totalTime + $d['QueueTime'];
			}
			if ($totalDone > 0) {
				$avgtime = ($totalTime / $totalDone);
				$esttime= ($totalActive) * $avgtime;
			} else {
				$avgtime = 0;
			}
			$qcount_by_targettype[$ttype] = array($pretext,$totalNew,$totalActive,(int)($avgtime));
		}
		return $qcount_by_targettype;
	}

	function getQueueCountResults($sessionId) {
		$qcounts = array();
		$qcountsall = array();
		if (!$qtypes = $this->getQueueTypes($sessionId)) {
			return array();
		}
		arsort($qtypes);
		foreach ((array)$qtypes as $t) {
			$qtype_active = 0;
			$qtype_avgtime = 0;
			$estminute = 0;
			$estsecond = 0;
			$qtype = $t['label'];
			$qcounts[$qtype] = $this->getQueueCountResultByQueueType($sessionId,$qtype);
			if ($qcounts[$qtype] === false) continue;
			if ($qcounts[$qtype]['acquisition']) {
				$pretext = $qcounts[$qtype]['acquisition'][0];
				$qtype_total = $qcounts[$qtype]['acquisition'][1];
				$qtype_active = $qcounts[$qtype]['acquisition'][2];
				$qtype_avgtime = $qcounts[$qtype]['acquisition'][3];
				if ($qcounts[$qtype]['focus']) {
					$type_ratio = ($qtype_active > 0) ? $qcounts[$qtype]['focus'][2] / $qtype_active:1;
					$qtype_avgtime += $type_ratio * $qcounts[$qtype]['focus'][3];
				}
			}
			$esttime= ($qtype_active) * $qtype_avgtime;
			$qcountsall[$qtype] = array($pretext,$qtype_total,$qtype_active,(int)$qtype_avgtime,$esttime);
		}
		return $qcountsall;
	}

	function getTemplates() {
		$q='select `template-filename` name  from HoleFinderPrefsData where `template-filename` <> "" group by `template-filename` order by DEF_timestamp desc;';
		return $this->mysql->getSQLResult($q);
	}

	function getPrivilegeInfo() {
		$q='select `DEF_id`, `description` from '.DB_PROJECT.'.privileges';
		return $this->mysql->getSQLResult($q);
	}

	function getNodeNames($settings_table) {
		$sql = 'SELECT name from '.$settings_table.' group by `name` ';
		$results = $this->mysql->getSQLResult($sql);
		$names = array();
		if (!is_array($results) || !count($results)) return array();
		foreach ($results as $r)
			if (strlen($r['name']) > 0 && substr($r['name'],0,1) === strtoupper(substr($r['name'],0,1)))
				$names[]=$r['name'];
		return $names;
	}

	function getSettingsData($user_id,$table,$name,$latest_timestamp=false) {
		$qtime = ($latest_timestamp===false) ? '':" and a.`DEF_timestamp` <= '".$latest_timestamp."' ";
		$sql = 'SELECT a.* from `'.$table.'` a'
        . ' left join `SessionData` s on a.`REF|SessionData|session`=s.`DEF_id`'
        . ' where s.`REF|UserData|user`='.$user_id.' and a.`name`=\''.$name.'\' '
				. $qtime
        . ' ORDER BY a.`DEF_timestamp` DESC'
        . ' LIMIT 0,1';
		$results = $this->mysql->getSQLResult($sql);
		if (!is_array($results[0])) return array();
		return $results[0];
	}

	function getSettingsById($table,$id) {
		$sql = 'SELECT * from `'.$table.'` '
			. 'where `DEF_id`='.$id.' ';
		$results = $this->mysql->getSQLResult($sql);
		return $results[0];
	}

	function getUserFocusSequenceDataByName($user_id,$table,$name,$latest_timestamp=false) {
		global $leginondata;
		$qtime = ($latest_timestamp===false) ? '':" and a.`DEF_timestamp` <= '".$latest_timestamp."' ";
		$sql = 'SELECT a.* from `'.$table.'` a'
					. ' left join `SessionData` s on a.`REF|SessionData|session`=s.`DEF_id`'
					. ' where s.`REF|UserData|user`='.$user_id.' and a.`node name`=\''.$name.'\' '
					. $qtime
					. ' ORDER BY a.`DEF_timestamp` DESC'
					. ' LIMIT 0,1';
		$results = $leginondata->mysql->getSQLResult($sql);
		return $results;
	}

	function getUserFocusSettingDataByName($user_id,$nodename,$focusname,$latest_timestamp=false) {
		$qtime = ($latest_timestamp===false) ? '':" and a.`DEF_timestamp` <= '".$latest_timestamp."' ";
		$sql = 'SELECT a.* from `FocusSettingData` a'
					. ' left join `SessionData` s on a.`REF|SessionData|session`=s.`DEF_id`'
					. ' where s.`REF|UserData|user`='.$user_id.' and a.`node name`=\''.$nodename.'\' and a.`name`=\''.$focusname.'\''
					. $qtime
					. ' ORDER BY a.`DEF_timestamp` DESC'
					. ' LIMIT 0,1';
		$results = $this->mysql->getSQLResult($sql);
		return $results;
	}

	function getBeamTiltMeasurements($session) {
		$sql = 'SELECT `SUBD|beam tilt|x` as btiltx '
					.', `SUBD|beam tilt|y` as btilty '
					.', `mean defocus` '
					.', unix_timestamp(`DEF_timestamp`) as unix_timestamp '
					.'from BeamTiltMeasurementData '
					.'where `REF|SessionData|session` = '.$session;
		return $this->mysql->getSQLResult($sql);
	}

	function onlyUploadedImagesInSession($sessionId) {
		$sql = 'SELECT count(i.`hostname`) as nonappion '
					.' from '
					.'`ScopeEMData` s '
					.'left join `InstrumentData` i '
					.'on i.`DEF_id` = s.`REF|InstrumentData|tem` '
					.'where s.`REF|SessionData|session` = '.$sessionId.' '
					.'and i.`hostname` NOT LIKE "appion" ';
		$results = $this->mysql->getSQLResult($sql);
		if (is_array($results) && $results[0]['nonappion'] == 0) {
			return true;
		} else {
			return false;
		}
	}

	function getCsValueFromSession($sessionId) {
		// return Cs value in mm
		$sql = 'SELECT i.cs '
			.'from '
			.'`InstrumentData` i '
			.'left join `ScopeEMData` s '
			.'on s.`REF|InstrumentData|tem` = i.`DEF_id` '
			.'where s.`REF|SessionData|session` = '.$sessionId.' '
			.'group by i.cs ';
		$results = $this->mysql->getSQLResult($sql);
		if (is_array($results) && count($results) == 1) {
			return $results[0]['cs']*1e3;
		} else {
			// There should only be one Cs value per session
			return false;
		}
	}

	function getNFramesSavedFromImage($imageId) {
		$sql = 'SELECT c.`nframes`, c.`save frames` '
					.' from '
					.'`CameraEMData` c '
					.'left join `AcquisitionImageData` a '
					.'on c.`DEF_id` = a.`REF|CameraEMData|camera` '
					.'where a.`DEF_id` = '.$imageId.' '
					.' ';
		$results = $this->mysql->getSQLResult($sql);
		if (is_array($results) && count($results) > 0) {
			if ( $results[0]['save frames'] != 1 ) return false;
			return $results[0]['nframes'];
		}
		return false;
	}

}

function rsum($v, $w) {
	$v += $w;
	return $v;
}

function resolveKey($key) {
    if (str_starts_with($key, 'REF|')) {
        return substr($key, strrpos($key, '|') + 1).' id';
    }
    return $key;
}

$leginondata = new leginondata();

?>
