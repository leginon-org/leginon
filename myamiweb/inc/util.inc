<?php

/**
 *	The Leginon software is Copyright under 
 *	Apache License, Version 2.0
 *	For terms of the license agreement
 *	see  http://leginon.org
 */
//initialization
$HTTP_USER_AGENT = $_SERVER['HTTP_USER_AGENT'] ?? '';
$BName = '';
$BVersion = '';
$BPlatform = '';

define('USR_BROWSER_AGENT', trim(browser('b')));
define('USR_PLATFORM_AGENT', trim(browser('p')));

//--- Detect Browser, Platform
function browser($n) 
/* {{{ */
{ 
 global $HTTP_USER_AGENT, $BName, $BVersion, $BPlatform; 

 // Browser 
 if(preg_match("/(opera) ([0-9]{1,2}.[0-9]{1,3}){0,1}/i",$HTTP_USER_AGENT,$match) || preg_match("%(opera/)([0-9]{1,2}.[0-9]{1,3}){0,1}%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "Opera"; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%(konqueror)/([0-9]{1,2}.[0-9]{1,3})%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "Konqueror"; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%(lynx)/([0-9]{1,2}.[0-9]{1,2}.[0-9]{1,2})%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "Lynx "; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%(links) \(([0-9]{1,2}.[0-9]{1,3})%",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "Links "; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%(msie) ([0-9]{1,2}.[0-9]{1,3})%",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "MSIE "; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%(netscape6)/(6.[0-9]{1,3})%",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "Netscape "; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%mozilla/5%",$HTTP_USER_AGENT)) 
 { 
 $BName = "Netscape"; $BVersion="Unknown"; 
 } 
 elseif(preg_match("%(mozilla)/([0-9]{1,2}.[0-9]{1,3})%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BName = "Netscape "; $BVersion=$match[2]; 
 } 
 elseif(preg_match("%w3m%i",$HTTP_USER_AGENT)) 
 { 
 $BName = "w3m"; $BVersion="Unknown"; 
 } 
 else{$BName = "Unknown"; $BVersion="Unknown";} 

 // System 
 if(preg_match("%linux%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "Linux"; 
 } 
 elseif(preg_match("%win32%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "Windows"; 
 } 
 elseif((preg_match("%(win)([0-9]{2})%i",$HTTP_USER_AGENT,$match)) || (preg_match("%(windows) ([0-9]{2})%i",$HTTP_USER_AGENT,$match))) 
 { 
 $BPlatform = "Windows $match[2]"; 
 } 
 elseif(preg_match("%(winnt)([0-9]{1,2}.[0-9]{1,2}){0,1}%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BPlatform = "Windows NT $match[2]"; 
 } 
 elseif(preg_match("%(windows nt)(
 ){0,1}([0-9]{1,2}.[0-9]{1,2}){0,1}%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BPlatform = "Windows NT $match[3]"; 
 } 
 elseif(preg_match("%mac%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "Macintosh"; 
 } 
 elseif(preg_match("%(sunos) ([0-9]{1,2}.[0-9]{1,2}){0,1}%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BPlatform = "SunOS $match[2]"; 
 } 
 elseif(preg_match("%(beos) r([0-9]{1,2}.[0-9]{1,2}){0,1}%i",$HTTP_USER_AGENT,$match)) 
 { 
 $BPlatform = "BeOS $match[2]"; 
 } 
 elseif(preg_match("%freebsd%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "FreeBSD"; 
 } 
 elseif(preg_match("%openbsd%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "OpenBSD"; 
 } 
 elseif(preg_match("%irix%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "IRIX"; 
 } 
 elseif(preg_match("%os/2%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "OS/2"; 
 } 
 elseif(preg_match("%plan9%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "Plan9"; 
 } 
 elseif(preg_match("%unix%i",$HTTP_USER_AGENT) || preg_match("%hp-ux%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "Unix"; 
 } 
 elseif(preg_match("%osf%i",$HTTP_USER_AGENT)) 
 { 
 $BPlatform = "OSF"; 
 } 
 else{$BPlatform = "Unknown";} 


if ($n=='b') {
$rval=$BName;
} elseif ($n=='v') {
$rval=$BVersion;
} elseif ($n=='p') {
$rval=$BPlatform;
} elseif ($n=='t') {
$rval=$BName." ".$BVersion." ".$BPlatform;
}
return $rval;
} 
/* }}} */

// --- iconlink, a PHP class to display Icons

class iconlink {

	var $links = array();
	var $titles = array();
	var $subtitles = array();
	var $images = array();
	var $targets = array();
	var $imagepath = "";
	var $align = 'center';
	var $cols = 3;
	var $onimg = "_on.gif";
	var $offimg = "_off.gif";

	function addlink($link, $title, $subtitle='', $image='', $target='_blank') {
		$this->links[] = $link;
		$this->titles[] = $title;
		$this->subtitles[] = $subtitle;
		$this->images[] = $image;
		$this->targets[] = $target;
	}

	function setImagePath($path) {
		$this->imagepath=$path;
	}

	function getScript() {
		$crlf="\n";
		$script = "<script><!-- \n";
		for ($i=0; $i<count($this->links); $i++) {
			if (!empty($this->images[$i]))
			  $script .= "link".$i."_off = new Image();".$crlf
			  ."link".$i."_off.src = '".$this->imagepath.$this->images[$i].$this->offimg."';".$crlf
			  ."link".$i."_on = new Image();".$crlf
			  ."link".$i."_on.src = '".$this->imagepath.$this->images[$i].$this->onimg."';".$crlf;
		}
		$script .= $crlf
		. 'function mousein(num) { '.$crlf
	 	. ' document.images[eval("\"link" + num + "\"")].src = eval("link" + num + "_on.src");'.$crlf
		. '}'.$crlf
		. $crlf
		. 'function mouseout(num) { '.$crlf
		. ' document.images[eval("\"link" + num + "\"")].src = eval("link" + num + "_off.src");'.$crlf
		. '}'.$crlf
		. ' // --> </script>'.$crlf;
		return $script;
	}

	function getHtmlTableIcons($mod) {
		$crlf = "\n";
		$script = $crlf
			.'<table border=0 cellspacing=10 align='.$this->align.'>'.$crlf;

		$cpt=-1;

		for ($i=0; $i<count($this->links); $i++) {
			$cpt++;
			if ($cpt % $mod == 0) {
				$nrow = '<tr align='.$this->align.' valign=top>'.$crlf;
				$script .= ($i>1) ? "</tr>".$crlf.$nrow : $nrow;
			}
			$script .= "<td>".$crlf
				."<a class=\"header\" target=\"".$this->targets[$i]."\" href='".$this->links[$i]."'".$crlf;

			if (!empty($this->images[$i]))
			$script .= "onMouseOver='mousein(".$i.")'".$crlf
				."onMouseOut='mouseout(".$i.")'";

			$script .=">".$crlf
				.$this->titles[$i]."<br>".$crlf;

			if (!empty($this->images[$i]))
			$script	.="<img border=0 name='link".$i."' src='"
				.$this->imagepath.$this->images[$i].$this->offimg."'></a>".$crlf
				."<br><small>".$this->subtitles[$i]."</small>".$crlf
				."</td>".$crlf;

		}
		$script .= "</tr>".$crlf."</table>".$crlf;
		return $script;
	}

	function Display() {
		echo $this->getScript();
		echo $this->getHtmlTableIcons($this->cols);
	}
	
}

class dropdown {

	var $alignment='rightbottom';
	var $height=80;
	var $width=80;
	var $closeval="x";
	// declared for PHP 8.2+ (no dynamic properties); null = previous implicit value
	var $html;
	var $menuname;
	var $menunameid;

	function __construct($menuname, $id="") {
		$this->menuname=$menuname;
		$this->menunameid=($id) ? $id : md5($menuname);
	}

	function setContent($content){
		$this->html="<a onClick=\"return overlay(this, '".$this->menunameid
				."', '".$this->alignment."')\">"
				.$this->menuname."</a>";
		$this->html.='<div id="'.$this->menunameid.'" '
			.' style="position:absolute; display:none; '
			.'border: 1px solid black;'
			.$this->__dimension()
			.'background-color: white; padding: 4px">'
			.$this->__close()
			.$content
			.'</div>';
	}

	function setClose($val) {
		$this->closeval=$val;
	}

	function display(){
		return $this->html;
	}

	function __dimension() {
		$dim="";
		if ($this->height) {
			$dim.="height:".$this->height."px;";
		}
		if ($this->width) {
			$dim.="width:".$this->width."px;";
		}
		return $dim;
	}

	function __close() {
			return '<div align="right" ><a href="#" onClick="overlayclose(\''.$this->menunameid.'\'); return false">'
			.$this->closeval
			.'</a></div>';
	}
}

function divtitle($title) {
	$htmlstr = '
	<div style="border-radius: 2px; margin: 2px; padding: 6px; border:2px solid #696969; background-color:#D4E0EE; 
	 font-family: Helvetica,Arial,sans-serif; font-weight: normal; color: #3F4F4F; font-size: 120%; ">
	'.$title.'
	</div>
	';
	return $htmlstr;
}

function opendivbubble() {
	$htmlstr = '
	<div style="border-radius: 10px; margin: 10px; padding: 6px; border:2px solid #B9B9B9; background-color:#F8FAFF; 
	 font-family: Helvetica,Arial,sans-serif; font-weight: normal; color: #3F4F4F; font-size: 100%;
	 line-height: 150%; ">
	';
	return $htmlstr;
}


function getFileSize($filename, $precision, $unit="") {
	if (!is_file($filename))
		return false;
	
	if (!($bytes=filesize($filename)) || $bytes < 0)
	       return false;

	$units = array (
		0 => 'Bytes',
		1 => 'kB',
		2 => 'MB',
		3 => 'GB',
		4 => 'TB',
		'B' => '0',
		'kB' => '1',
		'MB' => '2',
		'GB' => '3',
		'TB' => '4'
		);

	$setlevel=($unit) ? $units[$unit] : -1;

	$bytes_org = $bytes;
	for ($level = 0; $bytes >= 1024 ; $level++) {
		if ($setlevel==$level)
			break;
		$bytes /= 1024;     
	}
  
  
	if (!$ext=$units[$level]) {
		$bytes=$bytes_org; 
		$ext=$units[0]; 
	}
	return round($bytes, $precision).' '.$ext;
}

function getmicrotime()
{
   list($usec, $sec) = explode(" ", microtime());
   return ((float)$usec + (float)$sec);
}

function matrix($a11, $a12, $a21, $a22) {
	return array(
			'1'=>array('1'=>$a11, '2'=>$a12),
			'2'=>array('1'=>$a21, '2'=>$a22)
		);
}

function matrix_inverse($matrix) {
	$a11 = $matrix[1][1];
	$a12 = $matrix[1][2];
	$a21 = $matrix[2][1];
	$a22 = $matrix[2][2];
	$d = $a11*$a22-$a12*$a21;
	return matrix($a22/$d, -$a12/$d, -$a21/$d, $a11/$d);
	
}

function matrix_multiply($matrix, $vector) {
	$vect=array();
	foreach ($matrix as $i=>$row) {
		$k=0;
		foreach ($row as $v) {
			$vect[$i] = ($vect[$i] ?? 0) + $v * $vector[$k];
			$k++;
		}
	}
	return $vect;
}

function displayMatrix($matrix) {
	$html='
		<table border="0" cellspacing="0" cellpadding="0">
			<tr>
				<td class="bgcolor3" height="1" width="1"></td>
				<td class="bgcolor3" height="1" width="3"></td>
				<td class="bgcolor0" height="1" width="20"></td>
				<td class="bgcolor3" height="1" width="3"></td>
				<td class="bgcolor3" height="1" width="1"></td>
			</tr>
			<tr>
				<td class="bgcolor3" width="1"></td>
				<td colspan=3 class="bgcolor0"  >
				<table cellspacing="5" cellpadding="5">
	';
	if (is_array($matrix))
		foreach ($matrix as $m) {
			$cells = (is_array($m)) ? $m : array($m);
			$html .= '			<tr>'."\n";
			foreach ($cells as $cell) 
				$html .= '				<td>'.$cell.'</td>'."\n";
			$html .= '			</tr>'."\n";
		}
	$html .= '
				</table>
				</td>
				<td class="bgcolor3" width="1">
				</td>
			</tr>
			<tr>
				<td class="bgcolor3" height="1" width="1"></td>
				<td class="bgcolor3" height="1" width="3"></td>
				<td class="bgcolor0" height="1" width="40"></td>
				<td class="bgcolor3" height="1" width="3"></td>
				<td class="bgcolor3" height="1" width="1"></td>
			</tr>
		</table>
	<br>
	';
	return $html;
}

function format_filename_str($filename) {
	$filestr = preg_replace('%[[:alnum:]]+_(.*)%', '\1', $filename);
	$filestr = preg_replace('%00%', '', $filestr);
	return $filestr;
}

function format_sci_number($data, $decimal=null, $nohtmlsup=false) {
	$power = 0;
	$sup1 = ($nohtmlsup) ? 'E' : 'x10<sup>';
	$sup2 = ($nohtmlsup) ? '' : '</sup>';
	if (!$data) return $data;
	$data_org = $data;
	$neg = ($data<0) ? true : false;
	if ($neg)
		$data *= -1;
	if (!isset($decimal)) { $decimal = 2; }
	if ($data < 1) {
		while ($data < 1) {
			$data *= 10;
			$power++;
		}
		$data = sprintf("%0.".$decimal."f".$sup1."-".$power.$sup2, $data);

	} elseif ($data > 10) {
		while ($data > 10) {
			$data /= 10;
			$power++;
		}
		$data = sprintf("%0.".$decimal."f".$sup1.$power.$sup2, $data);
	}
	else $data=sprintf("%0.".$decimal."f", abs($data_org));
	if ($power==1)
		$data = sprintf("%0.".$decimal."f", abs($data_org));
	if ($neg)
		$data = "-".$data;
return $data;

}

function format_angle_degree($data) {
	return number_format(($data), 1,'.','').'&deg;';
}

function format_micro_number($data) {
	return number_format(($data/1e-6), 2,'.','').' &mu;m';
}

function format_nano_number($data) {
	return number_format(($data/1e-9), 3,'.','').' nm';
}

function format_reciprocal_nano_number($data) {
	return number_format(($data/1e-9), 3,'.','').' nm<sup>-1</sup>';
}

function format_angstrom_number($data) {
	return number_format(($data/1e-10), 3,'.','').' &Aring;';
}

function format_reciprocal_angstrom_number($data) {
	return number_format(($data/1e-8), 2,'.','').' &Aring;<sup>-1</sup>';
}

function formatnumber2decimal($number) {
	if (is_numeric($number))
		$number=number_format($number,2,'.','');
	return $number;
}

function sec2time($second) {
	$h=floor($second/3600);
	$m=floor(($second-$h*3600)/60);
	$s=$second-$h*3600-$m*60;
	$s=str_pad($s, 2, "0", STR_PAD_LEFT);
	$m=str_pad($m, 2, "0", STR_PAD_LEFT);
	$time="$h:$m:$s";
	return $time;
}

function formatHtmlRow($k, $v) {
	if($k) $k .= ":";
	$cell[]="<td>$v</td>";
  foreach (func_get_args() as $i=>$arg) {
    if ($i>1) {
      $cell[]="<td>$arg</td>";
    }
  }
  return '<tr><td><span class="datafield0">'
    .$k.'</span></td>'
    .join("",$cell).'</tr>'."\n";
}

function formatArrayHtmlRow() {
	$row = "<tr>\n";
  foreach ((array) func_get_args() as $col) {
		$row .= "<td>".$col."</td>\n";
	}
	$row .= "</tr>\n";
	return $row;
}

function dumpData($data, $keys="") {
	if (!is_array($data))
		return;
	$crlf = "\n";
	$sep = "	";
	$dump = "<pre>";
	$first = current($data);
	$keys = ($keys) ? $keys : (is_array($first) ? array_keys($first) : '0');
	if (is_array($keys))
		$dump .= implode($sep, $keys).$crlf;
	foreach ($data as $d) {
		$f=array();
		if (is_array($keys)) {
			foreach ($keys as $k) {
				$f[] = $d[$k];
			}
		} else {
			$f[] = $d;
		}
		$dump .= implode($sep, $f).$crlf;
	}
	$dump .= "</pre>";
	return $dump;
}

function downloadfromfile($tmpfile, $filename="") {
	if (empty($filename))
		$filename = $tmpfile;

	$mime_type = (USR_BROWSER_AGENT == 'MSIE' || USR_BROWSER_AGENT == 'OPERA')
	? 'application/octetstream'
	: 'application/octet-stream';
	$mime_type = "application/force-download";

	$now = gmdate('D, d M Y H:i:s') . ' GMT';

	header('Content-Type: ' . $mime_type);
	header('Expires: ' . $now);
	header("Cache-Control: no-store, no-cache, must-revalidate");
	if (USR_BROWSER_AGENT == 'MSIE') {
		header('Content-Disposition: inline; filename="' . $filename . '"');
		header('Cache-Control: must-revalidate, post-check=0, pre-check=0');
		header('Pragma: public');
	} else {
		header('Content-Disposition: attachment; filename="' . $filename . '"');
		header('Pragma: no-cache');
	}
	readfile($tmpfile);
}

function display_table($title, $content) {
	$html = '
<table border="0" cellpadding="1" cellspacing="1">
		 <tr  class="bgimg1" height="20"> 
			<td>'.$title.'
			</td> 
		</tr>
		 <tr>
		<td>
		<div class="textarea">'.$content.'</div>
		</td>
		 </tr>
		</table> 
	';
	return $html;
}

function array2table($data, $columns=array(), $display_header=false, $tableoption="class='tableborder' border='1' cellpadding='5'") {
	$fields = ($columns) ? $columns : array_keys((array)($data[0] ?? null));
	$html = "<table $tableoption >";
	if ($display_header) {
		$html .= "<thead><tr>\n";
		$option="";
		foreach ($fields as $field=>$label) {
			$l = (is_string($label)) ? $label : $field;
			if (is_array($label)) {
				$l=$label[0];
				$option=$label[1];
			} else {
				$option="";
			}
			$html .= "<td $option ><b>".$l."</b></td>";
		}
		$html .= "</tr></thead>\n";
	}
	$html .= "<tbody>";
	foreach ((array)$data as $n=>$row) {
		$html .= "<tr>\n";
		foreach ($fields as $k=>$v) {
			$field = is_numeric($k) ? $v : $k;
			if (is_array($row[$field])) {
				$l=$row[$field][0];
				$option=" ".$row[$field][1]." ";
			} else {
				$l=$row[$field];
				$option="";
			}
			if (empty($l))
				continue;
			$html .= "<td$option>"
			.$l
			."</td>";
		}
		$html .= "</tr>\n";
	}
	$html .= "</tbody>";
	$html .= "</table>";
	return $html;
}

function array2json($array, $jsonobj="jsonobj") {
/*
// --- convert php array into json object --- //
Array (
    "id1" => Array (
            "key1" => "val1",
            "key2" => "val2"
        )
    "id2" => Array (
            "key1" => "val1",
            "key2" => "val2"
        )
)

returns:

var jsonarray={
	'id1': {'key1': 'val1', 'key2': 'val2'},
	'id2': {'key1': 'val1', 'key2': 'val2'}
}
*/
	$js="var $jsonobj={\n";
	$jsdata=array();
	foreach ((array)$array as $key=>$data) {
		$json=array();
		foreach ($data as $k=>$v) {
			$json[]="'$k': '$v'";
		}
		$jsdata[]="'$key': {".join(',', $json).'}';
	}
	$js .= join(",\n", $jsdata);
	$js .="}\n";

	return $js;
}

function js_vars_from_post() {
	$str='';
	foreach ($_POST as $k=>$v) {
		$k=trim($k);
		$v=trim($v);
		if (!is_bool($v)) {
			$v = '"'.addslashes($v).'"';
		}
		$str .= 'var js_post_'.$k.'= '.$v.";\n";
	}
	return $str;
}

function ls($dir, $filter="") {
	$files = array();
	if (!$filter)
		$filter=".*";
	if ($dh = opendir($dir)) {
    while (($file = readdir($dh)) !== false) {
     if (preg_match('%'.$filter.'%',$file)) {
			 $files[]=$file;
     }
		}
		closedir($dh);
	}
	return $files;
}

function array_stats($a) {
	// min, max and median use all values. mean and stddev use all values for
	// up to 12 of them; above that, 10% are trimmed from each end (robust to outliers).
	$a = array_values($a);
	sort($a, SORT_NUMERIC);
	$len = count($a);
	if ($len == 0) {
		return array('median'=>null, 'max'=>null, 'min'=>null, 'mean'=>null, 'stddev'=>null);
	}
	$min = $a[0];
	$max = $a[$len-1];

	// median: middle value, or average of the two middle values
	$mid = intdiv($len, 2);
	$median = ($len % 2) ? $a[$mid] : ($a[$mid-1] + $a[$mid]) / 2;

	$trim = ($len > 12) ? intval($len * 0.10) : 0;
	$used = array_slice($a, $trim, $len - 2*$trim);
	$n = count($used);
	$mean = array_sum($used) / $n;
	$sumsqdev = 0.0;
	foreach ($used as $v) $sumsqdev += ($v - $mean) * ($v - $mean);
	// sample standard deviation over the values used for the mean
	$stddev = ($n > 1) ? sqrt($sumsqdev / ($n - 1)) : 0;

	$results['median'] = $median;
	$results['max'] = $max;
	$results['min'] = $min;
	$results['mean'] = $mean;
	$results['stddev'] = $stddev;
	return $results;
}
	
function from_POST() {
  $r = array();
  $keys=array_keys($_POST);
	foreach(func_get_args() as $arg) {
		if (in_array($arg,$keys)) {
			$r[]=trim(($_POST[$arg] ?? null));
		}
	}
  return $r;
}

function checkExtensions() {
	$required_extensions=array('xml', 'mysql', 'gd', 'mrc');
	$extensions=get_loaded_extensions();
	$notloaded=false;
	foreach ($required_extensions as $ext) {
		if (!in_array($ext, $extensions)) {
			$notloaded[]=$ext;
		}
	}
	if ($notloaded) {
			$err='<!DOCTYPE HTML PUBLIC "-//W3C//DTD HTML 4.01 Transitional//EN" "http://www.w3.org/TR/html4/loose.dtd">';
			$err.='<html><body><div style="border: 1px solid #FF0000; padding: 10px 10px">';
			$err.="<p>Check your PHP extensions <b>".ini_get('extension_dir')."</b></p><p>cannot load:\n";
			foreach($notloaded as $ext) {
				$err.='<pre><b>'.$ext.'</b> '.$ext.'.so required</pre>';
			}
			$err.='</p>';
			$err.='</div></body></html>';
			echo $err;
			exit;
	}
}

?>
