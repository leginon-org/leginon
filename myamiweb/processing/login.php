<?php
require_once "inc/particledata.inc";
require_once "inc/util.inc";
require_once "inc/leginon.inc";
require_once "inc/project.inc";
require_once "inc/processing.inc";

if (($_POST['login'] ?? null)) {
  $errors=checkLogin();
  if ($errors) loginform($errors);
  $previous=($_GET['prev'] ?? null);
  if (($_GET['expId'] ?? null)) $previous.="?expId=$_GET[expId]";
  header("location:$previous");
}

loginform();

function loginform($extra=false) {
    processing_header('Appion Login','Appion Login',false,false);
    $formAction=$_SERVER['PHP_SELF'];
    $expId=($_GET['expId'] ?? null);
    $prev=($_GET['prev'] ?? null);
    if ($expId) $formAction.="?expId=$expId";
    if (!$expId && $prev) $formAction.="?prev=$prev";
    if ($expId && $prev) $formAction.="&prev=$prev";

    if ($extra) echo "<font color='#cc3333' size='+2'>$extra</font>\n<hr/>\n";

    displayLogin($formAction);

    processing_footer();
    exit;
  }
?>
